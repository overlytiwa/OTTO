#include "services.hpp"
#include <algorithm>
#include <chrono>
#include <condition_variable>
#include <mutex>
#include <cstdlib>
#ifdef _WIN32
#include <windows.h>
#include <winhttp.h>
#else
#include <curl/curl.h>
#endif
namespace desktop {
using otto::ports::Result;
#ifdef _WIN32
namespace {
struct Handle {
    HINTERNET value = nullptr;
    ~Handle() {
        if (value)
            WinHttpCloseHandle(value);
    }
};
Result failed() {
    return GetLastError() == ERROR_WINHTTP_TIMEOUT ? Result::Timeout : Result::Error;
}

struct AsyncRequest {
    HINTERNET request;
    std::mutex mutex;
    std::condition_variable notified;
    DWORD status = 0, size = 0, error = 0;
    bool installed = false;
    char data[512]{};
    const std::atomic_bool& cancelled;
    const std::chrono::steady_clock::time_point deadline;

    static void CALLBACK notify(HINTERNET, DWORD_PTR context, DWORD status, void* info, DWORD length) {
        auto* self = reinterpret_cast<AsyncRequest*>(context);
        if (!self || status == WINHTTP_CALLBACK_STATUS_HANDLE_CREATED)
            return;
        std::lock_guard<std::mutex> lock(self->mutex);
        self->status = status;
        self->size = length;
        if (status == WINHTTP_CALLBACK_STATUS_REQUEST_ERROR && length >= sizeof(WINHTTP_ASYNC_RESULT))
            self->error = static_cast<WINHTTP_ASYNC_RESULT*>(info)->dwError;
        self->notified.notify_one();
    }
    AsyncRequest(HINTERNET value, const std::atomic_bool& token,
                 std::chrono::steady_clock::time_point limit)
        : request(value), cancelled(token), deadline(limit) {
        DWORD_PTR context = reinterpret_cast<DWORD_PTR>(this);
        if (!WinHttpSetOption(request, WINHTTP_OPTION_CONTEXT_VALUE, &context, sizeof(context)))
            return;
        installed = WinHttpSetStatusCallback(request, notify,
                                             WINHTTP_CALLBACK_FLAG_ALL_COMPLETIONS |
                                                 WINHTTP_CALLBACK_FLAG_HANDLES,
                                             0) != WINHTTP_INVALID_STATUS_CALLBACK;
    }
    ~AsyncRequest() {
        if (!WinHttpCloseHandle(request) || !installed)
            return;
        std::unique_lock<std::mutex> lock(mutex);
        // HANDLE_CLOSING is the last callback. It also releases the read buffer.
        notified.wait(lock, [&] { return status == WINHTTP_CALLBACK_STATUS_HANDLE_CLOSING; });
    }
    template <class Invoke> Result run(Invoke invoke, DWORD expected) {
        if (cancelled)
            return Result::Cancelled;
        if (std::chrono::steady_clock::now() >= deadline)
            return Result::Timeout;
        {
            std::lock_guard<std::mutex> lock(mutex);
            status = 0;
        }
        if (!invoke() && GetLastError() != ERROR_IO_PENDING)
            return failed();
        std::unique_lock<std::mutex> lock(mutex);
        while (!status && !cancelled && std::chrono::steady_clock::now() < deadline)
            notified.wait_until(lock, std::min(deadline, std::chrono::steady_clock::now() +
                                                             std::chrono::milliseconds(35)));
        if (cancelled)
            return Result::Cancelled;
        if (std::chrono::steady_clock::now() >= deadline)
            return Result::Timeout;
        if (status == expected)
            return Result::Ready;
        return error == ERROR_WINHTTP_TIMEOUT ? Result::Timeout : Result::Error;
    }
};
} // namespace
Result postAudio(const std::string& endpoint, const std::string& wav, unsigned timeout,
                 const std::atomic_bool& cancelled, std::string& json) {
    if (cancelled)
        return Result::Cancelled;
    if (!validEndpoint(endpoint))
        return Result::Error;
    if (!timeout)
        return Result::Timeout;
    std::wstring url(endpoint.begin(), endpoint.end());
    URL_COMPONENTS parts{};
    parts.dwStructSize = sizeof(parts);
    parts.dwHostNameLength = parts.dwUrlPathLength = parts.dwExtraInfoLength = DWORD(-1);
    parts.dwUserNameLength = parts.dwPasswordLength = DWORD(-1);
    if (!WinHttpCrackUrl(url.c_str(), 0, 0, &parts) || parts.nScheme != INTERNET_SCHEME_HTTPS ||
        parts.dwUserNameLength || parts.dwPasswordLength || cancelled)
        return Result::Error;
    std::wstring host(parts.lpszHostName, parts.dwHostNameLength);
    std::wstring path =
        parts.dwUrlPathLength ? std::wstring(parts.lpszUrlPath, parts.dwUrlPathLength) : L"/";
    if (parts.dwExtraInfoLength)
        path.append(parts.lpszExtraInfo, parts.dwExtraInfoLength);
    Handle context{WinHttpOpen(L"OTTO/0.3.0", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, nullptr, nullptr,
                               WINHTTP_FLAG_ASYNC)};
    if (!context.value)
        return failed();
    const DWORD protocols = 0x00000800 | 0x00002000; // TLS 1.2 and TLS 1.3.
    DWORD security = protocols;
    if (!WinHttpSetOption(context.value, WINHTTP_OPTION_SECURE_PROTOCOLS, &security, sizeof(security))) {
        security = 0x00000800;
        if (!WinHttpSetOption(context.value, WINHTTP_OPTION_SECURE_PROTOCOLS, &security,
                              sizeof(security)))
            return failed();
    }
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(timeout);
    WinHttpSetTimeouts(context.value, timeout, timeout, timeout, timeout);
    Handle connection{WinHttpConnect(context.value, host.c_str(), parts.nPort, 0)};
    if (!connection.value)
        return failed();
    const auto handle =
        WinHttpOpenRequest(connection.value, L"POST", path.c_str(), nullptr, WINHTTP_NO_REFERER,
                           WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE);
    if (!handle)
        return failed();
    AsyncRequest request(handle, cancelled, deadline);
    if (!request.installed)
        return failed();
    DWORD disabled =
        WINHTTP_DISABLE_REDIRECTS | WINHTTP_DISABLE_COOKIES | WINHTTP_DISABLE_AUTHENTICATION;
    if (!WinHttpSetOption(handle, WINHTTP_OPTION_DISABLE_FEATURE, &disabled, sizeof(disabled)))
        return failed();
    const auto length = static_cast<DWORD>(wav.size());
    auto sent = request.run(
        [&] {
            return WinHttpSendRequest(handle, L"Content-Type: audio/wav\r\nAccept: application/json\r\n",
                                      DWORD(-1), const_cast<char*>(wav.data()), length, length,
                                      reinterpret_cast<DWORD_PTR>(&request));
        },
        WINHTTP_CALLBACK_STATUS_SENDREQUEST_COMPLETE);
    if (sent != Result::Ready)
        return sent;
    const auto received = request.run([&] { return WinHttpReceiveResponse(handle, nullptr); },
                                      WINHTTP_CALLBACK_STATUS_HEADERS_AVAILABLE);
    if (received != Result::Ready)
        return received;
    DWORD code = 0, size = sizeof(code);
    if (!WinHttpQueryHeaders(handle, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                             WINHTTP_HEADER_NAME_BY_INDEX, &code, &size, WINHTTP_NO_HEADER_INDEX) ||
        code != 200)
        return Result::Error;
    wchar_t contentType[128]{};
    size = sizeof(contentType);
    if (!WinHttpQueryHeaders(handle, WINHTTP_QUERY_CONTENT_TYPE, WINHTTP_HEADER_NAME_BY_INDEX,
                             contentType, &size, WINHTTP_NO_HEADER_INDEX))
        return Result::Error;
    std::wstring type(contentType);
    if (type.substr(0, type.find(L';')) != L"application/json")
        return Result::Error;
    while (!cancelled) {
        if (std::chrono::steady_clock::now() >= deadline)
            return Result::Timeout;
        auto result = request.run(
            [&] { return WinHttpReadData(handle, request.data, sizeof(request.data), nullptr); },
            WINHTTP_CALLBACK_STATUS_READ_COMPLETE);
        if (result != Result::Ready)
            return result;
        const auto read = request.size;
        if (!read)
            return Result::Ready;
        if (json.size() + read > 2048)
            return Result::Error;
        json.append(request.data, read);
    }
    return Result::Cancelled;
}
#else
namespace {
std::size_t write(char* bytes, std::size_t size, std::size_t count, void* destination) {
    auto& json = *static_cast<std::string*>(destination);
    const auto length = size * count;
    if (json.size() + length > 2048)
        return 0;
    json.append(bytes, length);
    return length;
}
int progress(void* token, curl_off_t, curl_off_t, curl_off_t, curl_off_t) {
    return static_cast<const std::atomic_bool*>(token)->load();
}
} // namespace
Result postAudio(const std::string& endpoint, const std::string& wav, unsigned timeout,
                 const std::atomic_bool& cancelled, std::string& json) {
    if (cancelled)
        return Result::Cancelled;
    if (!validEndpoint(endpoint))
        return Result::Error;
    if (!timeout)
        return Result::Timeout;
    static const auto init = curl_global_init(CURL_GLOBAL_DEFAULT);
    if (init != CURLE_OK)
        return Result::Error;
    struct Transfer {
        CURL* handle = curl_easy_init();
        curl_slist* headers = nullptr;
        ~Transfer() {
            if (handle)
                curl_easy_cleanup(handle);
            curl_slist_free_all(headers);
        }
    } transfer;
    if (!transfer.handle)
        return Result::Error;
    auto* c = transfer.handle;
    transfer.headers = curl_slist_append(nullptr, "Content-Type: audio/wav");
    if (!transfer.headers)
        return Result::Error;
    auto* headers = curl_slist_append(transfer.headers, "Accept: application/json");
    if (!headers)
        return Result::Error;
    transfer.headers = headers;
    curl_easy_setopt(c, CURLOPT_HTTPHEADER, transfer.headers);
    curl_easy_setopt(c, CURLOPT_URL, endpoint.c_str());
    curl_easy_setopt(c, CURLOPT_PROTOCOLS_STR, "https");
    curl_easy_setopt(c, CURLOPT_DISALLOW_USERNAME_IN_URL, 1L);
    curl_easy_setopt(c, CURLOPT_FOLLOWLOCATION, 0L);
    curl_easy_setopt(c, CURLOPT_SSL_VERIFYPEER, 1L);
    curl_easy_setopt(c, CURLOPT_SSL_VERIFYHOST, 2L);
    if (const char* ca = std::getenv("SSL_CERT_FILE"); ca && *ca)
        curl_easy_setopt(c, CURLOPT_CAINFO, ca);
    curl_easy_setopt(c, CURLOPT_SSLVERSION, CURL_SSLVERSION_TLSv1_2);
    curl_easy_setopt(c, CURLOPT_NOSIGNAL, 1L);
    curl_easy_setopt(c, CURLOPT_TIMEOUT_MS, long(timeout));
    curl_easy_setopt(c, CURLOPT_POSTFIELDS, wav.data());
    curl_easy_setopt(c, CURLOPT_POSTFIELDSIZE, long(wav.size()));
    curl_easy_setopt(c, CURLOPT_WRITEFUNCTION, write);
    curl_easy_setopt(c, CURLOPT_WRITEDATA, &json);
    curl_easy_setopt(c, CURLOPT_NOPROGRESS, 0L);
    curl_easy_setopt(c, CURLOPT_XFERINFOFUNCTION, progress);
    curl_easy_setopt(c, CURLOPT_XFERINFODATA, &cancelled);
    // Short waits also interrupt a server that has stopped sending data entirely.
    struct Multi {
        CURLM* handle = curl_multi_init();
        CURL* attached = nullptr;
        ~Multi() {
            if (attached)
                curl_multi_remove_handle(handle, attached);
            if (handle)
                curl_multi_cleanup(handle);
        }
    } multi;
    if (!multi.handle || curl_multi_add_handle(multi.handle, c) != CURLM_OK)
        return Result::Error;
    multi.attached = c;
    int running = 0;
    do {
        if (cancelled)
            return Result::Cancelled;
        if (curl_multi_perform(multi.handle, &running) != CURLM_OK)
            return Result::Error;
        if (running && curl_multi_poll(multi.handle, nullptr, 0, 35, nullptr) != CURLM_OK)
            return Result::Error;
    } while (running);
    int queued = 0;
    auto* completion = curl_multi_info_read(multi.handle, &queued);
    if (!completion || completion->msg != CURLMSG_DONE)
        return Result::Error;
    auto status = completion->data.result;
    if (cancelled)
        return Result::Cancelled;
    if (status == CURLE_OPERATION_TIMEDOUT)
        return Result::Timeout;
    if (status != CURLE_OK)
        return Result::Error;
    long code = 0;
    char* type = nullptr;
    curl_easy_getinfo(c, CURLINFO_RESPONSE_CODE, &code);
    curl_easy_getinfo(c, CURLINFO_CONTENT_TYPE, &type);
    std::string_view mime = type ? type : "";
    return code == 200 && mime.substr(0, mime.find(';')) == "application/json" ? Result::Ready
                                                                               : Result::Error;
}
#endif
} // namespace desktop
