// port_config.h — Bishoujo Mangekyou 1 (美少女万华镜1 -被诅咒之传说少女-)
// settings for the shared artemis-compat macOS host (engine/src/host/port_app.mm).
#pragma once

#define PORT_TITLE                         "美少女万华镜1"
#define PORT_TITLE_QUOTED                  "《美少女万华镜1》"
#define PORT_EXEC_NAME                     "Mangekyou1"
#define PORT_BUNDLE_ID                     "com.omegastar.mangekyou1.macos"
#define PORT_PREF_GAME_DIR                 "Mangekyou1GameDirectory"
#define PORT_PREF_LIMIT60                  "Mangekyou1Limit60FPS"
#define PORT_SUPPORT_DIR                   "Mangekyou1"
#define PORT_SAVE_SUBDIR                   "savedata"
#define PORT_HOME_ENV                      "MANGEKYOU1_HOME"
#define PORT_GAME_DIR_ENV                  "MANGEKYOU1_GAME_DIR"
#define PORT_DEFAULT_GAME_DIR_REL          "Projects/Gal/美少女万华镜1"
#define PORT_PACK_NAME                     "root.pfs"
#define PORT_PACK_HINT                     "root.pfs 与分卷 (root.pfs.000..002)"
#define PORT_STAGE_W                       1280
#define PORT_STAGE_H                       720

#define PORT_PC_SAVE_REL                   "savedata"
#define PORT_PC_SAVE_LABEL                 "PC 版"

// Full-CG whitelist unlock + first-boot auto-seed:
// Only gallery/unlock fields in g.script are merged; save0001..0009 ghost slots
// in 全CG存档/savedata/saveg.dat's g.system are never imported.
#define PORT_HAS_CG_UNLOCK                 1
#define PORT_CG_UNLOCK_REL                 "全CG存档/savedata/saveg.dat"
#define PORT_AUTO_SEED_SAVES_ON_FIRST_BOOT 1

#define PORT_MANUAL1_REL                   "移植与解码说明.txt"
#define PORT_MANUAL1_TITLE                 "移植与解码说明"
#define PORT_MANUAL1_MENU                  "查看移植与解码说明…"
#define PORT_MANUAL1_CP932                 NO
#define PORT_MANUAL2_REL                   ""
#define PORT_MANUAL2_TITLE                 ""
#define PORT_MANUAL2_MENU                  ""
#define PORT_MANUAL2_CP932                 NO

// Physical macOS keyCode -> Windows VK, aligned with system/table/list_android.tbl
// csv.advkey: Esc (27: MWOFF/EXIT) strictly distinct from Backspace (8: MWOFF/EXIT),
// Enter (13: CLICK), Space (32: MWOFF), PgUp/Up/F1 (33/38/112: BACKLOG),
// PgDn/Down (34/40: CLICK), Left/Right (37/39: QSAVE/QLOAD), Ctrl (17: skip),
// F2 (113: MENU), F3 (114: AUTO), F4 (115: SKIP), F5/F6 (116/117: LB/RB),
// F7/F8 (118/119: SAVE/LOAD), plus standard Z/X and F9..F12.
static inline int PortKeyCodeForPhysicalKey(unsigned short keyCode) {
    switch (keyCode) {
        case 53:  return 27;  // Escape -> MWOFF / EXIT
        case 51:  return 8;   // Backspace -> MWOFF / EXIT
        case 36:              // Return -> CLICK
        case 76:  return 13;  // Keypad Enter -> CLICK
        case 49:  return 32;  // Space -> MWOFF
        case 0:   return 65;  // A
        case 15:  return 82;  // R
        case 1:   return 83;  // S
        case 9:   return 86;  // V
        case 13:  return 87;  // W
        case 6:   return 90;  // Z
        case 7:   return 88;  // X
        case 115: return 36;  // Home
        case 119: return 35;  // End
        case 116: return 33;  // PageUp -> BACKLOG
        case 121: return 34;  // PageDown -> CLICK
        case 123: return 37;  // Left -> QSAVE / LT
        case 124: return 39;  // Right -> QLOAD / RT
        case 125: return 40;  // Down -> CLICK / DW
        case 126: return 38;  // Up -> BACKLOG / UP
        case 59:              // Left Control -> force skip
        case 62:  return 17;  // Right Control -> force skip
        case 122: return 112; // F1 -> BACKLOG / jump
        case 120: return 113; // F2 -> MENU
        case 99:  return 114; // F3 -> AUTO
        case 118: return 115; // F4 -> SKIP
        case 96:  return 116; // F5 -> LB
        case 97:  return 117; // F6 -> RB
        case 98:  return 118; // F7 -> SAVE / L2
        case 100: return 119; // F8 -> LOAD / R2
        case 101: return 120; // F9
        case 109: return 121; // F10
        case 103: return 122; // F11
        case 111: return 123; // F12
        default:  return 0;
    }
}
