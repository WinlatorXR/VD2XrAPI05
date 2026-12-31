#include "capture.h"

#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Foundation.Metadata.h>
#include <winrt/Windows.Graphics.Capture.h>
#include <winrt/Windows.Graphics.DirectX.h>
#include <winrt/Windows.Graphics.DirectX.Direct3D11.h>

#include <windows.graphics.capture.interop.h>
#include <windows.graphics.directx.direct3d11.interop.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <cwctype>
#include <functional>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace wxr {

using namespace winrt::Windows::Graphics::Capture;
using winrt::Windows::Graphics::DirectX::Direct3D11::IDirect3DDevice;
using ::Windows::Graphics::DirectX::Direct3D11::IDirect3DDxgiInterfaceAccess;
using winrt::Windows::Graphics::DirectX::DirectXPixelFormat;
using winrt::Windows::Graphics::SizeInt32;

struct CaptureSource::Impl {
  GraphicsCaptureItem item{nullptr};
  Direct3D11CaptureFramePool framePool{nullptr};
  GraphicsCaptureSession session{nullptr};
  IDirect3DDevice wgcDevice{nullptr};
  Microsoft::WRL::ComPtr<ID3D11Device> device;
  uint32_t poolWidth = 0;
  uint32_t poolHeight = 0;
};

namespace {

bool g_apartmentInitialized = false;

std::string HResultMessage(const char* what, HRESULT hr) {
  char buf[256];
  std::snprintf(buf, sizeof(buf), "%s (HRESULT 0x%08lx)", what,
                static_cast<unsigned long>(hr));
  return buf;
}

std::string WinRtMessage(const char* what, const winrt::hresult_error& e) {
  return std::string(what) + ": " + winrt::to_string(e.message());
}

std::wstring ToWide(const std::string& s) {
  if (s.empty()) return {};
  const int n = MultiByteToWideChar(CP_UTF8, 0, s.data(),
                                    static_cast<int>(s.size()), nullptr, 0);
  if (n <= 0) return {};
  std::wstring w(static_cast<size_t>(n), L'\0');
  MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), &w[0],
                      n);
  return w;
}

std::string ToUtf8(const std::wstring& w) {
  if (w.empty()) return {};
  const int n = WideCharToMultiByte(CP_UTF8, 0, w.data(),
                                    static_cast<int>(w.size()), nullptr, 0,
                                    nullptr, nullptr);
  if (n <= 0) return {};
  std::string s(static_cast<size_t>(n), '\0');
  WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), &s[0],
                      n, nullptr, nullptr);
  return s;
}

std::wstring Lower(std::wstring s) {
  for (wchar_t& c : s) c = static_cast<wchar_t>(std::towlower(c));
  return s;
}

bool MakeWgcDevice(ID3D11Device* d3d, IDirect3DDevice& out,
                   std::string& error) {
  if (!d3d) {
    error = "no D3D11 device";
    return false;
  }

  winrt::com_ptr<IDXGIDevice> dxgi;
  HRESULT hr = d3d->QueryInterface(IID_PPV_ARGS(dxgi.put()));
  if (FAILED(hr)) {
    error = HResultMessage("QueryInterface(IDXGIDevice)", hr);
    return false;
  }

  winrt::com_ptr<IInspectable> inspectable;
  hr = CreateDirect3D11DeviceFromDXGIDevice(dxgi.get(), inspectable.put());
  if (FAILED(hr)) {
    error = HResultMessage("CreateDirect3D11DeviceFromDXGIDevice", hr);
    return false;
  }

  out = inspectable.as<IDirect3DDevice>();
  return true;
}

// Windows Graphics Capture activation goes through the per-user
// CaptureService_<id> COM service. If that service gets stuck in StopPending,
// CreateForMonitor/CreateForWindow blocks inside DCOM for minutes (about four
// minutes on this machine) while the main thread - and therefore the tray icon
// message pump - is frozen, then fails with CO_E_SERVER_EXEC_FAILURE
// (0x80080005). Run item creation on an MTA worker with a short timeout and
// pump this thread's messages while waiting, so the relay menu still opens and
// a stuck service produces a clear failure instead of a dead tray icon.
constexpr auto kWgcItemTimeout = std::chrono::seconds(8);
std::atomic<bool> g_wgcItemStuck{false};

bool CreateItemWithTimeout(
    const char* what,
    const std::function<bool(GraphicsCaptureItem&, std::string&)>& create,
    GraphicsCaptureItem& item, std::string& error) {
  if (g_wgcItemStuck.load()) {
    error = std::string(what) +
            " skipped: Windows Graphics Capture service previously timed out "
            "(CaptureService stuck; reboot Windows or restart CaptureService)";
    return false;
  }

  struct Shared {
    GraphicsCaptureItem item{nullptr};
    std::string error;
    bool ok = false;
    bool done = false;
    std::mutex mutex;
    std::condition_variable cv;
  };
  // Heap-owned shared state: on timeout the worker is detached while still
  // blocked inside DCOM, so it must not reference stack locals (mutex, cv,
  // callback or `what`) after this function returns.
  auto shared = std::make_shared<Shared>();
  const std::string whatCopy = what;
  const std::function<bool(GraphicsCaptureItem&, std::string&)> createCopy =
      create;

  std::thread worker([shared, whatCopy, createCopy] {
    try {
      // All MTA threads share one apartment, so the GraphicsCaptureItem can be
      // handed back to the main thread without marshalling.
      winrt::init_apartment(winrt::apartment_type::multi_threaded);
    } catch (...) {
    }
    GraphicsCaptureItem local{nullptr};
    std::string localError;
    bool ok = false;
    try {
      ok = createCopy(local, localError);
    } catch (const winrt::hresult_error& e) {
      localError = WinRtMessage(whatCopy.c_str(), e);
    } catch (...) {
      localError = whatCopy + " failed";
    }
    {
      std::lock_guard<std::mutex> lock(shared->mutex);
      shared->item = local;
      shared->error = std::move(localError);
      shared->ok = ok;
      shared->done = true;
    }
    shared->cv.notify_all();
  });

  const auto deadline = std::chrono::steady_clock::now() + kWgcItemTimeout;
  bool timedOut = false;
  {
    std::unique_lock<std::mutex> lock(shared->mutex);
    while (!shared->done) {
      const auto now = std::chrono::steady_clock::now();
      if (now >= deadline) {
        timedOut = true;
        break;
      }
      lock.unlock();
      // Keep the relay's own windows (tray/menu) responsive during startup.
      MSG msg;
      while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
      }
      lock.lock();
      shared->cv.wait_until(
          lock, std::min(deadline, now + std::chrono::milliseconds(25)),
          [&] { return shared->done; });
    }
  }

  if (timedOut) {
    g_wgcItemStuck.store(true);
    worker.detach();  // still blocked inside DCOM; shared state outlives us
    error = whatCopy + " timed out after 8 s waiting for Windows " +
            "Graphics Capture (CaptureService may be stuck in StopPending; " +
            "reboot Windows or restart CaptureService)";
    return false;
  }

  worker.join();
  if (!shared->ok) {
    error = shared->error;
    if (error.find("80080005") != std::string::npos) {
      error += " [Windows Graphics Capture service failed to start; "
               "CaptureService may be stuck - reboot Windows]";
    }
    return false;
  }
  item = shared->item;
  return true;
}

bool CreateItemForMonitor(HMONITOR monitor, GraphicsCaptureItem& item,
                          std::string& error) {
  return CreateItemWithTimeout(
      "CreateForMonitor",
      [monitor](GraphicsCaptureItem& out, std::string& err) {
        try {
          auto interop = winrt::get_activation_factory<
              GraphicsCaptureItem, IGraphicsCaptureItemInterop>();
          const HRESULT hr = interop->CreateForMonitor(
              monitor, winrt::guid_of<GraphicsCaptureItem>(),
              winrt::put_abi(out));
          if (FAILED(hr)) {
            err = HResultMessage("CreateForMonitor", hr);
            return false;
          }
          return true;
        } catch (const winrt::hresult_error& e) {
          err = WinRtMessage("CreateForMonitor", e);
          return false;
        } catch (...) {
          err = "CreateForMonitor failed";
          return false;
        }
      },
      item, error);
}

bool CreateItemForWindow(HWND hwnd, GraphicsCaptureItem& item,
                         std::string& error) {
  return CreateItemWithTimeout(
      "CreateForWindow",
      [hwnd](GraphicsCaptureItem& out, std::string& err) {
        try {
          auto interop = winrt::get_activation_factory<
              GraphicsCaptureItem, IGraphicsCaptureItemInterop>();
          const HRESULT hr = interop->CreateForWindow(
              hwnd, winrt::guid_of<GraphicsCaptureItem>(), winrt::put_abi(out));
          if (FAILED(hr)) {
            err = HResultMessage("CreateForWindow", hr);
            return false;
          }
          return true;
        } catch (const winrt::hresult_error& e) {
          err = WinRtMessage("CreateForWindow", e);
          return false;
        } catch (...) {
          err = "CreateForWindow failed";
          return false;
        }
      },
      item, error);
}

bool StartSource(CaptureSource& source, GraphicsCaptureItem item,
                 Microsoft::WRL::ComPtr<ID3D11Device> device,
                 const std::string& label, bool captureCursor,
                 std::string& error) {
  StopCapture(source);

  try {
    auto impl = std::make_unique<CaptureSource::Impl>();
    impl->device = device;
    impl->item = item;

    const SizeInt32 size = item.Size();
    if (size.Width <= 0 || size.Height <= 0) {
      error = "capture item has no size";
      return false;
    }
    impl->poolWidth = static_cast<uint32_t>(size.Width);
    impl->poolHeight = static_cast<uint32_t>(size.Height);

    if (!MakeWgcDevice(device.Get(), impl->wgcDevice, error)) return false;

    impl->framePool = Direct3D11CaptureFramePool::CreateFreeThreaded(
        impl->wgcDevice, DirectXPixelFormat::B8G8R8A8UIntNormalized, 2, size);
    if (!impl->framePool) {
      error = "CreateFreeThreaded returned null";
      return false;
    }

    impl->session = impl->framePool.CreateCaptureSession(impl->item);
    if (!impl->session) {
      error = "CreateCaptureSession returned null";
      return false;
    }

    impl->session.IsCursorCaptureEnabled(captureCursor);
    if (winrt::Windows::Foundation::Metadata::ApiInformation::IsPropertyPresent(
            L"Windows.Graphics.Capture.GraphicsCaptureSession",
            L"IsBorderRequired")) {
      impl->session.IsBorderRequired(false);
    }
    impl->session.StartCapture();

    source.impl = std::move(impl);
    source.active = true;
    source.width = static_cast<uint32_t>(size.Width);
    source.height = static_cast<uint32_t>(size.Height);
    source.format = DXGI_FORMAT_B8G8R8A8_UNORM;
    source.hasFrame = false;
    source.label = label;
    return true;
  } catch (const winrt::hresult_error& e) {
    error = WinRtMessage("WGC start", e);
    StopCapture(source);
    return false;
  } catch (...) {
    error = "WGC start failed";
    StopCapture(source);
    return false;
  }
}

struct MonitorEnumCtx {
  int target = 0;
  int index = 0;
  HMONITOR primary = nullptr;
  HMONITOR found = nullptr;
};

BOOL CALLBACK MonitorEnumProc(HMONITOR monitor, HDC, LPRECT, LPARAM param) {
  auto* ctx = reinterpret_cast<MonitorEnumCtx*>(param);
  MONITORINFO info = {sizeof(MONITORINFO)};
  if (GetMonitorInfoW(monitor, &info) &&
      (info.dwFlags & MONITORINFOF_PRIMARY) != 0) {
    ctx->primary = monitor;
  }
  if (ctx->index == ctx->target) ctx->found = monitor;
  ++ctx->index;
  return TRUE;
}

struct WindowEnumCtx {
  bool hasNeedle = false;
  bool collectAll = false;
  std::wstring needle;
  HWND firstMatch = nullptr;
  HWND firstNonMinimizedMatch = nullptr;
  std::vector<HWND> matches;
  std::vector<WindowInfo> infos;
  std::vector<std::string> titles;
};

BOOL CALLBACK WindowEnumProc(HWND hwnd, LPARAM param) {
  auto* ctx = reinterpret_cast<WindowEnumCtx*>(param);

  if (!IsWindowVisible(hwnd)) return TRUE;
  const int length = GetWindowTextLengthW(hwnd);
  if (length <= 0) return TRUE;

  std::wstring title(static_cast<size_t>(length) + 1, L'\0');
  const int got = GetWindowTextW(hwnd, &title[0], length + 1);
  if (got <= 0) return TRUE;
  title.resize(static_cast<size_t>(got));
  if (title.empty()) return TRUE;

  const std::string utf8 = ToUtf8(title);
  ctx->titles.push_back(utf8);
  ctx->infos.push_back(WindowInfo{hwnd, utf8});

  if (ctx->hasNeedle) {
    const std::wstring lower = Lower(title);
    if (lower.find(ctx->needle) != std::wstring::npos) {
      ctx->matches.push_back(hwnd);
      if (!ctx->firstMatch) ctx->firstMatch = hwnd;
      if (!ctx->collectAll && !IsIconic(hwnd)) {
        ctx->firstNonMinimizedMatch = hwnd;
        return FALSE;
      }
    }
  }
  return TRUE;
}

struct MultiTitleCtx {
  std::vector<std::wstring> needles;
  std::vector<HWND> first;
  std::vector<HWND> firstNonMinimized;
};

BOOL CALLBACK MultiTitleEnumProc(HWND hwnd, LPARAM param) {
  auto* ctx = reinterpret_cast<MultiTitleCtx*>(param);

  if (!IsWindowVisible(hwnd)) return TRUE;
  const int length = GetWindowTextLengthW(hwnd);
  if (length <= 0) return TRUE;

  std::wstring title(static_cast<size_t>(length) + 1, L'\0');
  const int got = GetWindowTextW(hwnd, &title[0], length + 1);
  if (got <= 0) return TRUE;
  title.resize(static_cast<size_t>(got));
  if (title.empty()) return TRUE;

  const std::wstring lower = Lower(title);
  for (size_t i = 0; i < ctx->needles.size(); ++i) {
    if (ctx->needles[i].empty()) continue;
    if (lower.find(ctx->needles[i]) == std::wstring::npos) continue;
    if (!ctx->first[i]) ctx->first[i] = hwnd;
    if (!ctx->firstNonMinimized[i] && !IsIconic(hwnd)) {
      ctx->firstNonMinimized[i] = hwnd;
    }
    break;
  }
  return TRUE;
}

}  // namespace

CaptureSource::CaptureSource() = default;
CaptureSource::~CaptureSource() { StopCapture(*this); }

bool CaptureModuleInit(std::string& error) {
  if (g_apartmentInitialized) return true;
  try {
    winrt::init_apartment(winrt::apartment_type::multi_threaded);
    g_apartmentInitialized = true;
    return true;
  } catch (const winrt::hresult_error& e) {
    error = WinRtMessage("init_apartment", e);
    return false;
  } catch (...) {
    error = "init_apartment failed";
    return false;
  }
}

void CaptureModuleShutdown() {
  if (!g_apartmentInitialized) return;
  try {
    winrt::uninit_apartment();
  } catch (...) {
  }
  g_apartmentInitialized = false;
}

bool StartMonitorCapture(CaptureSource& source, int monitorIndex,
                         Microsoft::WRL::ComPtr<ID3D11Device> device,
                         std::string& error) {
  MonitorEnumCtx ctx;
  ctx.target = monitorIndex;
  EnumDisplayMonitors(nullptr, nullptr, MonitorEnumProc,
                      reinterpret_cast<LPARAM>(&ctx));

  HMONITOR monitor = ctx.found;
  if (monitorIndex == 0 && ctx.primary) monitor = ctx.primary;
  if (!monitor) {
    error = "monitor index " + std::to_string(monitorIndex) + " not found";
    return false;
  }

  GraphicsCaptureItem item{nullptr};
  if (!CreateItemForMonitor(monitor, item, error)) return false;

  if (!StartSource(source, item, device, "monitor", false, error)) return false;
  source.monitor = monitor;
  source.isWindow = false;
  return true;
}

bool StartWindowCapture(CaptureSource& source, HWND hwnd,
                        Microsoft::WRL::ComPtr<ID3D11Device> device,
                        bool captureCursor, std::string& error) {
  if (!hwnd || !IsWindow(hwnd)) {
    error = "invalid window handle";
    return false;
  }

  GraphicsCaptureItem item{nullptr};
  if (!CreateItemForWindow(hwnd, item, error)) return false;

  if (!StartSource(source, item, device, "window", captureCursor, error)) {
    return false;
  }
  source.hwnd = hwnd;
  source.isWindow = true;
  return true;
}

bool PollCapture(CaptureSource& source, ID3D11DeviceContext* context,
                 std::string& error) {
  source.newFrame = false;
  if (!source.active || !source.impl) return false;
  if (!context) {
    error = "no D3D11 context";
    return false;
  }

  try {
    auto frame = source.impl->framePool.TryGetNextFrame();
    if (!frame) return true;  // no new frame; keep the previous texture

    // A window capture's frame pool has a fixed size, and WGC clips the
    // source to that size rather than scaling it. The game resets its
    // swapchain from the menu resolution (800x600) to the match resolution
    // (e.g. 1280x1024); without Recreate the relay only sees the top-left
    // 800x600 of the 1280x1024 frame, which zooms everything ~1.6-1.7x and
    // makes head pitch/roll look wildly oversensitive. Recreate the pool at
    // the frame's ContentSize and drop this old-size frame.
    const SizeInt32 content = frame.ContentSize();
    if (content.Width > 0 && content.Height > 0 &&
        (static_cast<uint32_t>(content.Width) != source.impl->poolWidth ||
         static_cast<uint32_t>(content.Height) != source.impl->poolHeight)) {
      frame.Close();
      source.impl->framePool.Recreate(
          source.impl->wgcDevice,
          DirectXPixelFormat::B8G8R8A8UIntNormalized, 2, content);
      source.impl->poolWidth = static_cast<uint32_t>(content.Width);
      source.impl->poolHeight = static_cast<uint32_t>(content.Height);
      return true;
    }

    auto surface = frame.Surface();
    if (!surface) {
      frame.Close();
      return true;
    }

    auto access = surface.as<IDirect3DDxgiInterfaceAccess>();
    winrt::com_ptr<ID3D11Texture2D> frameTexture;
    const HRESULT hr =
        access->GetInterface(IID_PPV_ARGS(frameTexture.put()));
    if (FAILED(hr)) {
      frame.Close();
      error = HResultMessage("GetInterface(ID3D11Texture2D)", hr);
      return false;
    }

    D3D11_TEXTURE2D_DESC desc = {};
    frameTexture->GetDesc(&desc);
    if (desc.Width == 0 || desc.Height == 0) {
      frame.Close();
      return true;
    }

    if (!source.texture || source.width != desc.Width ||
        source.height != desc.Height || source.format != desc.Format) {
      source.texture.Reset();
      source.srv.Reset();

      D3D11_TEXTURE2D_DESC textureDesc = desc;
      textureDesc.Usage = D3D11_USAGE_DEFAULT;
      textureDesc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
      textureDesc.CPUAccessFlags = 0;
      textureDesc.MiscFlags = 0;

      HRESULT createHr = source.impl->device->CreateTexture2D(
          &textureDesc, nullptr, source.texture.GetAddressOf());
      if (FAILED(createHr)) {
        frame.Close();
        error = HResultMessage("CreateTexture2D(capture)", createHr);
        return false;
      }

      D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc = {};
      srvDesc.Format = desc.Format;
      srvDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
      srvDesc.Texture2D.MostDetailedMip = 0;
      srvDesc.Texture2D.MipLevels = 1;

      createHr = source.impl->device->CreateShaderResourceView(
          source.texture.Get(), &srvDesc, source.srv.GetAddressOf());
      if (FAILED(createHr)) {
        frame.Close();
        error = HResultMessage("CreateShaderResourceView(capture)", createHr);
        return false;
      }

      source.width = desc.Width;
      source.height = desc.Height;
      source.format = desc.Format;
    }

    context->CopyResource(source.texture.Get(), frameTexture.get());
    frame.Close();
    source.hasFrame = true;
    source.newFrame = true;
    return true;
  } catch (const winrt::hresult_error& e) {
    error = WinRtMessage("WGC frame", e);
    return false;
  } catch (...) {
    error = "WGC frame failed";
    return false;
  }
}

void StopCapture(CaptureSource& source) {
  if (source.impl) {
    try {
      if (source.impl->session) source.impl->session.Close();
    } catch (...) {
    }
    try {
      if (source.impl->framePool) source.impl->framePool.Close();
    } catch (...) {
    }
    source.impl.reset();
  }

  source.active = false;
  source.hasFrame = false;
  source.width = 0;
  source.height = 0;
  source.texture.Reset();
  source.srv.Reset();
}

HWND FindWindowByTitle(const std::string& needle) {
  if (needle.empty()) return nullptr;

  WindowEnumCtx ctx;
  ctx.hasNeedle = true;
  ctx.needle = Lower(ToWide(needle));
  EnumWindows(WindowEnumProc, reinterpret_cast<LPARAM>(&ctx));
  return ctx.firstNonMinimizedMatch ? ctx.firstNonMinimizedMatch
                                    : ctx.firstMatch;
}

std::vector<HWND> FindWindowsByTitle(const std::string& needle) {
  if (needle.empty()) return {};

  WindowEnumCtx ctx;
  ctx.hasNeedle = true;
  ctx.collectAll = true;
  ctx.needle = Lower(ToWide(needle));
  EnumWindows(WindowEnumProc, reinterpret_cast<LPARAM>(&ctx));
  return ctx.matches;
}

HWND FindFirstWindowByTitles(const std::vector<std::string>& needles) {
  if (needles.empty()) return nullptr;

  MultiTitleCtx ctx;
  ctx.needles.reserve(needles.size());
  for (const std::string& needle : needles) {
    ctx.needles.push_back(needle.empty() ? std::wstring()
                                         : Lower(ToWide(needle)));
  }
  ctx.first.assign(ctx.needles.size(), nullptr);
  ctx.firstNonMinimized.assign(ctx.needles.size(), nullptr);

  EnumWindows(MultiTitleEnumProc, reinterpret_cast<LPARAM>(&ctx));

  // Candidate order is the priority: the first tool in the list wins even if a
  // lower-priority tool happens to be higher in Z-order.
  for (HWND hwnd : ctx.firstNonMinimized) {
    if (hwnd) return hwnd;
  }
  for (HWND hwnd : ctx.first) {
    if (hwnd) return hwnd;
  }
  return nullptr;
}

std::vector<std::string> ListTopLevelWindows() {
  WindowEnumCtx ctx;
  EnumWindows(WindowEnumProc, reinterpret_cast<LPARAM>(&ctx));
  return ctx.titles;
}

std::vector<WindowInfo> ListTopLevelWindowInfo() {
  WindowEnumCtx ctx;
  EnumWindows(WindowEnumProc, reinterpret_cast<LPARAM>(&ctx));
  return ctx.infos;
}

std::string WindowTitle(HWND hwnd) {
  if (!hwnd || !IsWindow(hwnd)) return {};
  const int length = GetWindowTextLengthW(hwnd);
  if (length <= 0) return {};
  std::wstring title(static_cast<size_t>(length) + 1, L'\0');
  const int got = GetWindowTextW(hwnd, &title[0], length + 1);
  if (got <= 0) return {};
  title.resize(static_cast<size_t>(got));
  return ToUtf8(title);
}

}  // namespace wxr
