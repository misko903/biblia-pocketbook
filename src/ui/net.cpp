// Downloads over HTTPS with the libcurl of the reader, looked up only when it is needed.
#include <dlfcn.h>
#include <inkview.h>

#include <cstdio>

#include "platform.h"

namespace pf {

bool connect() { return (QueryNetwork() & NET_CONNECTED) || NetConnect(nullptr) == NET_OK; }

bool download(const std::string& url, const std::string& path, std::string& error) {
    static void* library = nullptr;
    for (const char* name : {"libcurl.so.4", "libcurl.so"})
        if (!library) library = dlopen(name, RTLD_NOW);
    const auto init = reinterpret_cast<void* (*)()>(library ? dlsym(library, "curl_easy_init") : nullptr);
    const auto set = reinterpret_cast<int (*)(void*, int, ...)>(library ? dlsym(library, "curl_easy_setopt") : nullptr);
    const auto perform = reinterpret_cast<int (*)(void*)>(library ? dlsym(library, "curl_easy_perform") : nullptr);
    const auto message = reinterpret_cast<const char* (*)(int)>(library ? dlsym(library, "curl_easy_strerror") : nullptr);
    const auto cleanup = reinterpret_cast<void (*)(void*)>(library ? dlsym(library, "curl_easy_cleanup") : nullptr);
    void* c = init && set && perform && message && cleanup ? init() : nullptr;
    if (!c) {
        error = "no libcurl";
        return false;
    }
    std::FILE* f = std::fopen(path.c_str(), "wb");
    if (!f) {
        cleanup(c);
        error = path;
        return false;
    }
    const std::string certificates = storage() + "/applications/biblia/cacert.pem";
    const long https = 2;
    set(c, 10002, url.c_str());            // CURLOPT_URL
    set(c, 10018, "biblia-pocketbook");    // USERAGENT
    set(c, 10065, certificates.c_str());   // CAINFO
    set(c, 52, 1L);                        // FOLLOWLOCATION
    set(c, 68, 5L);                        // MAXREDIRS
    set(c, 181, https);                    // PROTOCOLS
    set(c, 182, https);                    // REDIR_PROTOCOLS
    set(c, 78, 15L);                       // CONNECTTIMEOUT
    set(c, 13, 900L);                      // TIMEOUT
    set(c, 99, 1L);                        // NOSIGNAL
    set(c, 45, 1L);                        // FAILONERROR
    set(c, 10001, f);                      // WRITEDATA
    const int result = perform(c);
    bool ok = result == 0;
    if (!ok) error = std::string(message(result)) + " (" + std::to_string(result) + ")";
    cleanup(c);
    if (std::fclose(f) != 0 && ok) {
        ok = false;
        error = path;
    }
    if (!ok) std::remove(path.c_str());
    return ok;
}

}  // namespace pf
