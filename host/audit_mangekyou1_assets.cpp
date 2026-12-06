// audit_mangekyou1_assets.cpp — read-only offscreen ANGLE Metal audit of
// Bishoujo Mangekyou 1 (美少女万华镜1):
//   1. 4-volume encrypted pf8 chain (root.pfs + .000..002), 1280x720 system.ini,
//      list_android.tbl readability, and nested macos-port VFS exclusion;
//   2. ANGLE Metal pbuffer Compositor(1280, 720) dual CFF .otf font loading &
//      mixed CN/JP glyph rasterization with outline + shadow metrics;
//   3. External movie/hd/sakura.ogv + sakura_m.ogv alpha-mask playback;
//   4. End-to-end full-stream decode of all 3 external H.264+AAC movie/*.dat
//      clips (1280x720 RGBA frames + 48 kHz stereo PCM), all 7 external
//      movie/**/*.ogv clips, and all 29 deduplicated .ogv clips across the 4
//      .pfs volumes;
//   5. Shipped PC saves (savedata/{saveg.dat,system.dat,autosave.dat}) and
//      Full-CG bank (全CG存档/savedata/saveg.dat).
// Never opens a window, never plays audio out loud, never writes anywhere.

#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GLES2/gl2.h>

#include "audio/audio.h"
#include "config/ini.h"
#include "pack/pack_manager.h"
#include "render/compositor.h"
#include "render/video_decoder.h"
#include "render/video_player.h"
#include "save/native_save.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

#ifndef EGL_PLATFORM_ANGLE_ANGLE
#define EGL_PLATFORM_ANGLE_ANGLE 0x3202
#endif
#ifndef EGL_PLATFORM_ANGLE_TYPE_ANGLE
#define EGL_PLATFORM_ANGLE_TYPE_ANGLE 0x3203
#endif
#ifndef EGL_PLATFORM_ANGLE_TYPE_METAL_ANGLE
#define EGL_PLATFORM_ANGLE_TYPE_METAL_ANGLE 0x3489
#endif

namespace fs = std::filesystem;

namespace {

EGLDisplay g_dpy = EGL_NO_DISPLAY;
EGLSurface g_surf = EGL_NO_SURFACE;
EGLContext g_ctx = EGL_NO_CONTEXT;

void TeardownEgl() {
    if (g_dpy != EGL_NO_DISPLAY) {
        eglMakeCurrent(g_dpy, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
        if (g_ctx != EGL_NO_CONTEXT) {
            eglDestroyContext(g_dpy, g_ctx);
            g_ctx = EGL_NO_CONTEXT;
        }
        if (g_surf != EGL_NO_SURFACE) {
            eglDestroySurface(g_dpy, g_surf);
            g_surf = EGL_NO_SURFACE;
        }
        eglTerminate(g_dpy);
        g_dpy = EGL_NO_DISPLAY;
    }
}

void Require(bool ok, const std::string &msg) {
    if (!ok) {
        std::cerr << "AUDIT FAIL: " << msg << "\n";
        TeardownEgl();
        std::exit(1);
    }
}

std::vector<uint8_t> ReadDiskFile(const fs::path &p) {
    std::ifstream in(p, std::ios::binary | std::ios::ate);
    Require(bool(in), "open file " + p.string());
    const auto sz = in.tellg();
    Require(sz >= 0, "tellg " + p.string());
    std::vector<uint8_t> buf(static_cast<size_t>(sz));
    in.seekg(0);
    if (sz > 0) {
        Require(bool(in.read(reinterpret_cast<char *>(buf.data()), sz)),
                "read " + p.string());
    }
    return buf;
}

std::string NormPath(std::string s) {
    for (char &c : s) {
        c = (c == '\\') ? '/' : static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return s;
}

std::string LowerExt(const fs::path &p) {
    std::string ext = p.extension().string();
    for (char &c : ext) {
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return ext;
}

} // namespace

int main(int argc, char **argv) {
    const char *home = std::getenv("HOME");
    const std::string game_dir = argc >= 2
        ? argv[1]
        : (home ? std::string(home) + "/Projects/Gal/美少女万华镜1" : std::string());
    Require(!game_dir.empty(), "usage: audit_mangekyou1_assets <game_dir>");
    setenv("ANGLE_DEFAULT_PLATFORM", "metal", 1);

    // 1. Pack chain (root.pfs + .000..002), system.ini, list_android.tbl & VFS isolation
    artc::PackManager pm;
    Require(pm.OpenChain((fs::path(game_dir) / "root.pfs").string(), {}),
            "OpenChain(root.pfs)");
    std::cout << "[Audit] PFS volumes = " << pm.Packs().size() << "\n";
    Require(pm.Packs().size() == 4,
            "expected 4 PFS volumes (root.pfs + .000 + .001 + .002), got " +
                std::to_string(pm.Packs().size()));
    Require(!pm.Exists("macos-port/scripts/port.env"),
            "nested macos-port directory must be excluded from VFS LoosePath");

    std::vector<uint8_t> ini_bytes;
    Require(pm.Read("system.ini", ini_bytes), "read system.ini");
    artc::Ini ini;
    ini.Parse(std::string(ini_bytes.begin(), ini_bytes.end()));
    Require(ini.GetInt("WINDOWS", "WIDTH", 0) == 1280 &&
                ini.GetInt("WINDOWS", "HEIGHT", 0) == 720 &&
                ini.GetInt("ANDROID", "WIDTH", 0) == 1280 &&
                ini.GetInt("ANDROID", "HEIGHT", 0) == 720,
            "system.ini WINDOWS/ANDROID stage must be 1280x720");

    std::vector<uint8_t> tbl;
    Require(pm.Read("system/table/list_android.tbl", tbl),
            "read system/table/list_android.tbl");
    const std::string tbl_text(tbl.begin(), tbl.end());
    Require(tbl_text.find("advkey={") != std::string::npos &&
                tbl_text.find("SourceHanSerif-Bold.otf") != std::string::npos &&
                tbl_text.find("SourceHanSerif-Medium.otf") != std::string::npos,
            "list_android.tbl must contain advkey and SourceHanSerif OTF entries");

    // Initialize ANGLE Metal offscreen pbuffer
    auto getDisplay = reinterpret_cast<PFNEGLGETPLATFORMDISPLAYEXTPROC>(
        eglGetProcAddress("eglGetPlatformDisplayEXT"));
    if (getDisplay) {
        const EGLint a[] = {
            EGL_PLATFORM_ANGLE_TYPE_ANGLE,
            EGL_PLATFORM_ANGLE_TYPE_METAL_ANGLE,
            EGL_NONE
        };
        g_dpy = getDisplay(EGL_PLATFORM_ANGLE_ANGLE,
                           reinterpret_cast<void *>(EGL_DEFAULT_DISPLAY), a);
    }
    Require(g_dpy != EGL_NO_DISPLAY && eglInitialize(g_dpy, nullptr, nullptr), "EGL init");
    eglBindAPI(EGL_OPENGL_ES_API);
    const EGLint cfgA[] = {
        EGL_SURFACE_TYPE, EGL_PBUFFER_BIT,
        EGL_RENDERABLE_TYPE, EGL_OPENGL_ES2_BIT,
        EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, 8,
        EGL_NONE
    };
    EGLConfig cfg = nullptr;
    EGLint ncfg = 0;
    Require(eglChooseConfig(g_dpy, cfgA, &cfg, 1, &ncfg) && ncfg > 0, "eglChooseConfig");
    const EGLint pbA[] = {EGL_WIDTH, 128, EGL_HEIGHT, 128, EGL_NONE};
    g_surf = eglCreatePbufferSurface(g_dpy, cfg, pbA);
    const EGLint ctxA[] = {EGL_CONTEXT_CLIENT_VERSION, 2, EGL_NONE};
    g_ctx = eglCreateContext(g_dpy, cfg, EGL_NO_CONTEXT, ctxA);
    Require(g_surf != EGL_NO_SURFACE && g_ctx != EGL_NO_CONTEXT &&
                eglMakeCurrent(g_dpy, g_surf, g_surf, g_ctx),
            "EGL pbuffer");
    const char *renderer = reinterpret_cast<const char *>(glGetString(GL_RENDERER));
    std::cout << "[Audit] GL_RENDERER = " << (renderer ? renderer : "null") << "\n";
    Require(renderer && std::strstr(renderer, "Metal") != nullptr,
            "ANGLE renderer must be Metal");

    // 2. Dual CFF .otf fonts + mixed CN/JP outline/shadow text + sakura_m.ogv mask
    {
        artc::Compositor comp;
        comp.SetPackManager(&pm);
        comp.Init(1280, 720);

        Require(comp.LoadFont("font/SourceHanSerif-Bold.otf"),
                "LoadFont(font/SourceHanSerif-Bold.otf)");
        Require(comp.SetText("audit.bold",
                             "美少女万华镜：篝之雾枝「ようこそ、蓮華へ」Bold",
                             28.0f, 0xFFFFFF, 1100.0f,
                             {{"outline", "2"}, {"outlinecolor", "000000"}, {"shadow", "1"}}),
                "SetText with SourceHanSerif-Bold.otf");
        int bw = 0, bh = 0;
        Require(comp.GetMessageLayerMetrics("audit.bold", bw, bh) &&
                    bw > 250 && bw <= 1100 && bh >= 28,
                "SourceHanSerif-Bold.otf message metrics");

        Require(comp.LoadFont("font/SourceHanSerif-Medium.otf"),
                "LoadFont(font/SourceHanSerif-Medium.otf)");
        Require(comp.SetText("audit.medium",
                             "被诅咒之传说少女・深见夏彦 Medium 1280x720",
                             26.0f, 0xF0F0FF, 1100.0f,
                             {{"outline", "2"}, {"outlinecolor", "101020"}, {"shadow", "1"}}),
                "SetText with SourceHanSerif-Medium.otf");
        int mw = 0, mh = 0;
        Require(comp.GetMessageLayerMetrics("audit.medium", mw, mh) &&
                    mw > 250 && mw <= 1100 && mh >= 26,
                "SourceHanSerif-Medium.otf message metrics");
        comp.Update(0.0);
        comp.Draw();

        // 3. External movie/hd/sakura.ogv + sakura_m.ogv alpha mask via VFS LoosePath
        artc::Audio silent;
        silent.SetMasterMute(true);
        auto mainv = std::make_shared<std::vector<uint8_t>>();
        auto maskv = std::make_shared<std::vector<uint8_t>>();
        Require(pm.Read("movie/hd/sakura.ogv", *mainv) && !mainv->empty(),
                "read loose movie/hd/sakura.ogv");
        Require(pm.Read("movie/hd/sakura_m.ogv", *maskv) && !maskv->empty(),
                "read loose movie/hd/sakura_m.ogv");
        artc::VideoPlayer vp(comp, silent);
        Require(vp.Start(mainv, "500.z", true, false, 0, 0.0, maskv) && vp.HasMask(),
                "VideoPlayer Start(sakura.ogv + sakura_m.ogv) must activate alpha mask");
        vp.Update(40.0);
        comp.Update(40.0);
        comp.Draw();
        vp.Stop();
        comp.Shutdown();
        std::cout << "[Audit] Dual CFF OTF fonts (bold=" << bw << "x" << bh
                  << ", medium=" << mw << "x" << mh
                  << ") and movie/hd/sakura_m.ogv alpha mask OK\n";
    }

    // 4a. Full end-to-end decode of external movie/*.dat (H.264 + AAC MP4)
    {
        const fs::path movie_dir = fs::path(game_dir) / "movie";
        Require(fs::is_directory(movie_dir), "movie directory exists");
        std::vector<fs::path> dat_files;
        std::vector<fs::path> ext_ogv_files;
        for (const auto &entry : fs::recursive_directory_iterator(movie_dir)) {
            if (!entry.is_regular_file() && !entry.is_symlink()) continue;
            const std::string ext = LowerExt(entry.path());
            if (ext == ".dat") dat_files.push_back(entry.path());
            else if (ext == ".ogv") ext_ogv_files.push_back(entry.path());
        }
        std::sort(dat_files.begin(), dat_files.end());
        std::sort(ext_ogv_files.begin(), ext_ogv_files.end());

        size_t dat_total_frames = 0;
        size_t dat_total_pcm_frames = 0;
        for (const auto &dp : dat_files) {
            const std::string rel = fs::relative(dp, game_dir).generic_string();
            auto bytes = std::make_shared<std::vector<uint8_t>>(ReadDiskFile(dp));
            artc::VideoDecoder dec;
            Require(dec.Open(bytes), "open H.264 movie " + rel);
            artc::VideoDecoder::Frame f;
            size_t frames = 0;
            while (dec.Next(f)) {
                Require(f.width == 1280 && f.height == 720,
                        "expected 1280x720 H.264 frame in " + rel);
                ++frames;
            }
            Require(frames >= 2, "full H.264 decode to EOF in " + rel);
            dat_total_frames += frames;

            auto aud = dec.OpenAudio(false);
            Require(aud != nullptr && aud->SampleRate() == 48000,
                    "open 48kHz stereo AAC audio in " + rel);
            std::vector<int16_t> pcm(8192);
            size_t pcm_frames = 0;
            while (!aud->Ended()) {
                const size_t got = aud->ReadStereo(pcm.data(), pcm.size() / 2);
                if (got == 0) break;
                pcm_frames += got;
            }
            Require(pcm_frames > 0, "full AAC->PCM stereo decode in " + rel);
            dat_total_pcm_frames += pcm_frames;
            std::cout << "[Audit] H.264+AAC " << rel << ": " << frames
                      << " video frames, " << pcm_frames << " stereo PCM frames\n";
        }
        Require(dat_files.size() == 3,
                "expected 3 movie/*.dat H.264 movies, got " +
                    std::to_string(dat_files.size()));
        std::cout << "[Audit] External H.264+AAC .dat fully decoded: " << dat_files.size()
                  << " clips, " << dat_total_frames << " video frames, "
                  << dat_total_pcm_frames << " PCM frames\n";

        // 4b. Full end-to-end decode of external movie/**/*.ogv
        size_t ext_ogv_frames = 0;
        for (const auto &op : ext_ogv_files) {
            const std::string rel = fs::relative(op, game_dir).generic_string();
            auto bytes = std::make_shared<std::vector<uint8_t>>(ReadDiskFile(op));
            artc::VideoDecoder dec;
            Require(dec.Open(bytes), "open external .ogv " + rel);
            artc::VideoDecoder::Frame f;
            size_t frames = 0;
            while (dec.Next(f)) {
                Require(f.width == 1280 && f.height == 720,
                        "expected 1280x720 frame in " + rel);
                ++frames;
            }
            Require(frames >= 2 || dec.DurationMs() < 100.0,
                    "full external .ogv decode to EOF in " + rel);
            ext_ogv_frames += frames;
        }
        Require(ext_ogv_files.size() == 7,
                "expected 7 external movie/**/*.ogv clips, got " +
                    std::to_string(ext_ogv_files.size()));
        std::cout << "[Audit] External Theora .ogv fully decoded: " << ext_ogv_files.size()
                  << " clips, " << ext_ogv_frames << " frames\n";

        // 4c. Full end-to-end decode of all deduplicated .ogv across 4 .pfs volumes
        size_t pack_ogv = 0;
        size_t pack_ogv_frames = 0;
        std::set<std::string> seen_ogv;
        for (const auto &pack : pm.Packs()) {
            for (const auto &e : pack->Entries()) {
                const std::string n = NormPath(e.name);
                if (n.size() < 4 || n.compare(n.size() - 4, 4, ".ogv") != 0) continue;
                if (!seen_ogv.insert(n).second) continue;
                auto b = std::make_shared<std::vector<uint8_t>>();
                Require(pm.Read(n, *b) && !b->empty(), "read packed .ogv " + n);
                artc::VideoDecoder dec;
                Require(dec.Open(b), "open packed .ogv " + n);
                artc::VideoDecoder::Frame f;
                size_t frames = 0;
                while (dec.Next(f)) {
                    Require(f.width > 0 && f.height > 0, "valid dimensions in " + n);
                    ++frames;
                }
                Require(frames >= 2 || dec.DurationMs() < 100.0,
                        "full packed .ogv decode to EOF in " + n);
                pack_ogv_frames += frames;
                ++pack_ogv;
            }
        }
        std::cout << "[Audit] Packed Theora .ogv fully decoded: " << pack_ogv
                  << " unique clips, " << pack_ogv_frames << " frames\n";
        Require(pack_ogv == 29,
                "expected 29 unique packed .ogv clips across root.pfs..002, got " +
                    std::to_string(pack_ogv));
    }

    // 5. Shipped PC saves + Full-CG BOWG bank
    {
        const fs::path sd = fs::path(game_dir) / "savedata";
        std::string err;
        artc::NativeGlobals g;
        Require(artc::DecodeNativeGlobals(ReadDiskFile(sd / "saveg.dat"), g, err),
                "BOWG savedata/saveg.dat: " + err);
        Require(g.variables.count("g.config") == 1 && g.variables.count("g.system") == 1,
                "savedata/saveg.dat contains g.config and g.system");

        std::map<std::string, std::string> sys;
        Require(artc::DecodeNativeSystem(ReadDiskFile(sd / "system.dat"), sys, err),
                "BOWX savedata/system.dat: " + err);
        Require(!sys.empty(), "savedata/system.dat non-empty");

        artc::NativeSave asave;
        Require(artc::DecodeNativeSave(ReadDiskFile(sd / "autosave.dat"), asave, err),
                "BOWS savedata/autosave.dat: " + err);
        Require(!asave.variables.empty(), "savedata/autosave.dat has scenario variables");

        artc::NativeGlobals cg;
        Require(artc::DecodeNativeGlobals(
                    ReadDiskFile(fs::path(game_dir) / "全CG存档" / "savedata" / "saveg.dat"),
                    cg, err),
                "Full-CG BOWG 全CG存档/savedata/saveg.dat: " + err);
        Require(cg.variables.count("g.script") == 1 && !cg.variables["g.script"].empty(),
                "Full-CG saveg.dat has non-empty g.script");
        std::cout << "[Audit] Shipped BOWG/BOWX/BOWS + Full-CG g.script verified\n";
    }

    TeardownEgl();
    std::cout << "[Audit] ALL MANGEKYOU1 STATIC & OFFSCREEN METAL AUDITS PASSED.\n";
    return 0;
}
