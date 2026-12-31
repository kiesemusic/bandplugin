// Sample-Paket: wird nur in den Speicher eingeblendet, nicht geladen
#pragma once
#include <string>
#include <unordered_map>
#include <vector>
#include <cstdint>
#include <cstdlib>
#ifdef _WIN32
 #ifndef NOMINMAX
  #define NOMINMAX
 #endif
 #ifndef WIN32_LEAN_AND_MEAN
  #define WIN32_LEAN_AND_MEAN
 #endif
 #include <windows.h>
#else
 #include <fcntl.h>
 #include <sys/mman.h>
 #include <sys/stat.h>
 #include <unistd.h>
#endif
namespace ba {
struct Smp { const int16_t* d = nullptr; const int16_t* trk = nullptr; int st = 0, note = 0, dyn = 0, rr = 0, ch = 1, n = 0, an = 0, a = 0, z = 0, tn = 0; float cent = 0, g = 1, rms = 1; std::vector<int> K; int id = 0; };
/** Elektronische Sets ab 10, berechnet statt aufgenommen. elektroBau rechnet sie einmal je Programm, nie im Audio-Faden */ void elektroBau(); const std::vector<Smp>& elektro(); constexpr int kElektro = 17; /* so viele Sets gibt es insgesamt */
class Pack
{
public:
    std::unordered_map<std::string, std::vector<Smp>> I; std::string fehler;
    ~Pack() { close(); }
    void tausche (Pack& o) { std::swap (I, o.I); std::swap (fehler, o.fehler); std::swap (base, o.base); std::swap (size, o.size);
       #ifdef _WIN32
        std::swap (fh, o.fh); std::swap (mh, o.mh);
       #else
        std::swap (fd, o.fd);
       #endif
    }
    bool ok() const { return base != nullptr; }
    const std::vector<Smp>& get (const std::string& k) const { static const std::vector<Smp> e; auto i = I.find (k); return i == I.end() ? e : i->second; }
   #ifdef _WIN32
    bool open (const std::wstring& p, int nr = 0)
    {
        close(); fh = CreateFileW (p.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr); if (fh == INVALID_HANDLE_VALUE) { fehler = "Datei nicht gefunden"; return false; }
        LARGE_INTEGER s; GetFileSizeEx (fh, &s); size = (size_t) s.QuadPart; mh = CreateFileMappingW (fh, nullptr, PAGE_READONLY, 0, 0, nullptr); if (! mh) { close(); return false; } base = (const uint8_t*) MapViewOfFile (mh, FILE_MAP_READ, 0, 0, 0); return parse (nr);
    }
    void close() { I.clear(); if (base) UnmapViewOfFile (base); if (mh) CloseHandle (mh); if (fh != INVALID_HANDLE_VALUE) CloseHandle (fh); base = nullptr; mh = nullptr; fh = INVALID_HANDLE_VALUE; }
   #else
    bool open (const std::string& p, int nr = 0)
    {
        close(); fd = ::open (p.c_str(), O_RDONLY); if (fd < 0) { fehler = "Datei nicht gefunden"; return false; } struct stat s; fstat (fd, &s); size = (size_t) s.st_size; void* m = mmap (nullptr, size, PROT_READ, MAP_SHARED, fd, 0); if (m == MAP_FAILED) { close(); return false; } base = (const uint8_t*) m; return parse (nr);
    }
    void close() { I.clear(); if (base) munmap ((void*) base, size); if (fd >= 0) ::close (fd); base = nullptr; fd = -1; }
   #endif
private:
    const uint8_t* base = nullptr; size_t size = 0;
   #ifdef _WIN32
    HANDLE fh = INVALID_HANDLE_VALUE, mh = nullptr;
   #else
    int fd = -1;
   #endif
    /** Komplettdatei: ein Kopf (BAKOMPL1, Anzahl, je Teil Anfang und Laenge), dahinter die einzelnen Pakete unveraendert */
    bool parse (int nr)
    {
        const uint8_t* const alles = base; const size_t ganz = size; const uint8_t* base = alles; size_t size = ganz; if (alles && ganz > 4096 && std::memcmp (alles, "BAKOMPL1", 8) == 0) { uint32_t n; std::memcpy (&n, alles + 8, 4); uint64_t o = 0, l = 0; if (nr >= 0 && (uint32_t) nr < n && n < 100) { std::memcpy (&o, alles + 16 + 16 * nr, 8); std::memcpy (&l, alles + 24 + 16 * nr, 8); } if (l < 4096 || o > ganz || l > ganz - o) { close(); fehler = "Paket ist unvollstaendig"; return false; } base = alles + o; size = (size_t) l; }
        if (! base || size < 4096 || std::memcmp (base, "BAPACK02", 8) != 0) { close(); fehler = "Paket ist beschaedigt oder zu alt"; return false; }
        uint32_t n, of; std::memcpy (&n, base + 8, 4); std::memcpy (&of, base + 12, 4); if ((size_t) of > size || (size_t) n + 16 > size) { close(); fehler = "Paket ist unvollstaendig"; return false; }
        const char *p = (const char*) base + 16, *e = p + n; int id = 0;
        while (p < e)
        {
            const char* l = (const char*) std::memchr (p, '\n', (size_t) (e - p)); if (! l) l = e; std::string z (p, l); p = l + 1; std::vector<std::string> f; size_t a = 0; while (true) { const size_t b = z.find (';', a); f.push_back (z.substr (a, b == std::string::npos ? b : b - a)); if (b == std::string::npos) break; a = b + 1; } if (f.size() < 17) continue;
            Smp s; s.st = std::atoi (f[1].c_str()); s.note = std::atoi (f[2].c_str()); s.dyn = std::atoi (f[3].c_str()); s.rr = std::atoi (f[4].c_str()); s.cent = (float) zahl (f[5]); s.ch = std::atoi (f[6].c_str()); s.n = std::atoi (f[7].c_str()); const size_t o = (size_t) std::strtoull (f[8].c_str(), nullptr, 10); s.an = std::atoi (f[9].c_str()); s.a = std::atoi (f[10].c_str()); s.z = std::atoi (f[11].c_str()); s.g = (float) zahl (f[12]); s.rms = (float) zahl (f[13]); const size_t to = (size_t) std::strtoull (f[14].c_str(), nullptr, 10); s.tn = std::atoi (f[15].c_str());
            if (of + o + (size_t) s.n * (size_t) s.ch * 2 > size) { close(); fehler = "Paket ist unvollstaendig"; return false; }
            s.d = (const int16_t*) (base + of + o); if (s.tn) s.trk = (const int16_t*) (base + of + to); const char* q = f[16].c_str(); while (*q) { s.K.push_back (std::atoi (q)); q = std::strchr (q, ','); if (! q) break; ++q; } s.id = id++; I[f[0]].push_back (std::move (s));
        }
        return true;
    }
    static double zahl (const std::string& s) // unabhaengig von der Spracheinstellung des Hosts
    {
        double v = 0, f = 1; size_t i = 0; bool neg = false; if (i < s.size() && (s[i] == '-' || s[i] == '+')) neg = s[i++] == '-'; for (; i < s.size() && isdigit ((unsigned char) s[i]); ++i) v = v * 10 + (s[i] - '0'); if (i < s.size() && s[i] == '.') for (++i; i < s.size() && isdigit ((unsigned char) s[i]); ++i) v += (s[i] - '0') * (f *= .1); if (i < s.size() && (s[i] == 'e' || s[i] == 'E')) v *= std::pow (10., std::atoi (s.c_str() + i + 1)); return neg ? -v : v;
    }
};
} // namespace ba
