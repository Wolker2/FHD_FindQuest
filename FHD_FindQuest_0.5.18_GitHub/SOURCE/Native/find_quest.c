/* Unified FHDFindQuest.dll for Steam Rangers.exe 2.1.2500 (TimeDateStamp=0x6ac53b97, SizeOfImage=0x461000).
   Combines original quest-board scan bridge (Init/Probe/Reward/Target) with live StarMap minimap
   anchoring (SyncPos + TFormStarMap::InitLayout vtable hook). */
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef int i32;
typedef void *ptr;

#define STDCALL __attribute__((stdcall))
#define NAKED __attribute__((naked))
#define PAGE_EXECUTE_READWRITE 0x40u

__declspec(dllimport) i32 STDCALL VirtualProtect(
    ptr lpAddress, u32 dwSize, u32 flNewProtect, u32 *lpflOldProtect);

/* Verified RVAs for Steam Rangers.exe 2.1.2500 (0x6ac53b97, 0x461000) */
#define RVA_CLEAR_WIDE            0x00005d18u
#define RVA_FIND_CTRL_BY_NAME     0x000c5a08u
#define RVA_VTABLE_STARMAP_LAYOUT 0x00124e88u
#define RVA_STARMAP_LAYOUT_ORIG   0x00124f04u
#define RVA_GENERATOR             0x00322228u
#define RVA_GET_PLAYER            0x00347300u
#define RVA_BATTLE_SELECTOR       0x00351d90u
#define RVA_FIND_FORM_BY_NAME     0x003a4a64u
#define RVA_SEED                  0x00409008u
#define RVA_FORCED_BATTLE         0x004132d8u
#define RVA_BATTLE_SLOT           0x00413b08u

#define OFF_PARENT     0x14u
#define OFF_POS_X      0x20u
#define OFF_POS_Y      0x24u
#define OFF_SIZE_X     0x28u
#define OFF_SIZE_Y     0x2cu
#define OFF_ANCHOR_X   0x30u
#define OFF_ANCHOR_Y   0x34u
#define OFF_RECT_LEFT  0x60u
#define OFF_RECT_BOT   0x6cu
#define OFF_SCREEN_X   0x70u
#define OFF_SCREEN_Y   0x74u

static u8 *game;
static int enabled;
static i32 boardReward;
static u32 boardTarget;
static int boardBusy;
static u32 battleWeightsBuf[4096];

static u32 g_orig_layout;
static int g_hooked;

typedef struct {
    i32 x;
    i32 y;
} TPoint;

/* Delphi WideString (BSTR): 4-byte byte-length prefix immediately before UTF-16LE chars */
#define DEFINE_BSTR(sym, len_chars, ...) \
    static const struct { u32 byte_len; u16 chars[(len_chars) + 1]; } sym##_storage = { \
        (u32)((len_chars) * 2), { __VA_ARGS__, 0 } \
    }; \
    static inline const u16 *sym(void) { return sym##_storage.chars; }

DEFINE_BSTR(bstr_StarMap, 7, 'S','t','a','r','M','a','p')
DEFINE_BSTR(bstr_MapPanel, 8, 'M','a','p','P','a','n','e','l')
DEFINE_BSTR(bstr_MapPanelA, 9, 'M','a','p','P','a','n','e','l','A')
DEFINE_BSTR(bstr_BtnCtrl, 19, 'F','H','D','F','i','n','d','Q','u','e','s','t','C','o','n','t','r','o','l')

typedef struct ProbeFrame {
    ptr previous;
    ptr handler;
    u8 *player;
    u8 *savedPlanet;
    u8 *savedStar;
    u32 *seed;
    u32 savedSeed;
    u16 **message;
    u8 *battleData;
    u32 *battleWeights;
    u32 battleCount;
} ProbeFrame;

NAKED static ptr pebAddress(void) {
    __asm__ volatile("movl %fs:0x30,%eax;ret");
}

static void restoreContext(ProbeFrame *frame) {
    *(u8 **)(frame->player + 0x1c) = frame->savedPlanet;
    *(u8 **)(frame->player + 0x24) = frame->savedStar;
    *frame->seed = frame->savedSeed;
    for (u32 i = 0; i < frame->battleCount; ++i)
        *(u32 *)(frame->battleData + i * 80 + 0x4c) = frame->battleWeights[i];
}

static void clearText(u16 **message) {
    if (!*message) return;
    ptr textAddr = message;
    ptr clearWide = game + RVA_CLEAR_WIDE;
    __asm__ volatile("call *%1" : "+a"(textAddr) : "m"(clearWide)
                     : "ecx", "edx", "memory", "cc");
}

static int probeUnwind(u32 *exception, ProbeFrame *frame, ptr context, ptr dispatch) {
    (void)context;
    (void)dispatch;
    if (exception[1] & 6u) {
        restoreContext(frame);
        boardBusy = 0;
        boardReward = 0;
        boardTarget = 0;
        clearText(frame->message);
    }
    return 1;
}

static int matches(const u8 *site, const u8 *bytes, u32 size) {
    for (u32 i = 0; i < size; ++i)
        if (site[i] != bytes[i]) return 0;
    return 1;
}

static int initGameBase(void) {
    if (enabled) return 0;
    u8 *peb = (u8 *)pebAddress();
    if (!peb) return 1;
    game = *(u8 **)(peb + 8);
    if (!game || *(u16 *)game != 0x5a4du) return 2;
    u8 *nt = game + *(u32 *)(game + 0x3c);
    if (*(u32 *)nt != 0x4550u || *(u16 *)(nt + 24) != 0x10bu) return 2;
    if (*(u32 *)(nt + 24 + 56) != 0x461000u || *(u32 *)(nt + 8) != 0x6ac53b97u) return 3;
    static const u8 generatorBytes[9] = {0x55,0x8b,0xec,0x51,0xb9,0x68,0x00,0x00,0x00};
    static const u8 clearWideBytes[4] = {0x8b,0x10,0x85,0xd2};
    static const u8 battleSelectorBytes[7] = {0x55,0x8b,0xec,0x83,0xc4,0xe8,0x53};
    if (!matches(game + RVA_GENERATOR, generatorBytes, 9) ||
        !matches(game + RVA_CLEAR_WIDE, clearWideBytes, 4) ||
        !matches(game + RVA_BATTLE_SELECTOR, battleSelectorBytes, 7)) return 4;
    enabled = 1;
    return 0;
}

/* --- Live StarMap minimap outer bottom-left corner anchoring --- */

static void *delphi_find_form(const u16 *name) {
    void *res = 0;
    u32 fn = (u32)(game + RVA_FIND_FORM_BY_NAME);
    __asm__ volatile("call *%2\n\t" : "=a"(res) : "a"(name), "r"(fn) : "ecx", "edx", "memory");
    return res;
}

static void *delphi_find_ctrl(void *form, const u16 *name) {
    void *res = 0;
    u32 fn = (u32)(game + RVA_FIND_CTRL_BY_NAME);
    __asm__ volatile("call *%3\n\t" : "=a"(res) : "a"(form), "d"(name), "r"(fn) : "ecx", "memory");
    return res;
}

static void delphi_set_pos(void *ctrl, i32 x, i32 y) {
    TPoint pt;
    pt.x = x;
    pt.y = y;
    u32 *vt = *(u32 **)ctrl;
    u32 fn = vt[3];
    __asm__ volatile("call *%2\n\t" : : "a"(ctrl), "d"(&pt), "r"(fn) : "ecx", "memory");
}

static inline i32 rd_i32(const void *obj, u32 off) {
    return *(const i32 *)((const u8 *)obj + off);
}

static inline void *rd_ptr(const void *obj, u32 off) {
    return *(void *const *)((const u8 *)obj + off);
}

static int get_ctrl_bounds_in_parent(const void *ctrl, const void *btn_parent, i32 *out_left, i32 *out_bottom) {
    if (!ctrl) return 0;
    i32 w = rd_i32(ctrl, OFF_SIZE_X);
    i32 h = rd_i32(ctrl, OFF_SIZE_Y);
    if (w < 40 || h < 40 || w > 4000 || h > 4000) return 0;

    void *c_parent = rd_ptr(ctrl, OFF_PARENT);
    if (c_parent == btn_parent) {
        i32 left = rd_i32(ctrl, OFF_POS_X) - rd_i32(ctrl, OFF_ANCHOR_X);
        i32 top = rd_i32(ctrl, OFF_POS_Y) - rd_i32(ctrl, OFF_ANCHOR_Y);
        *out_left = left;
        *out_bottom = top + h;
        return 1;
    }
    if (btn_parent) {
        i32 p_ox = rd_i32(btn_parent, OFF_SCREEN_X) - rd_i32(btn_parent, OFF_ANCHOR_X);
        i32 p_oy = rd_i32(btn_parent, OFF_SCREEN_Y) - rd_i32(btn_parent, OFF_ANCHOR_Y);
        i32 rl = rd_i32(ctrl, OFF_RECT_LEFT);
        i32 rb = rd_i32(ctrl, OFF_RECT_BOT);
        if (rb > 40) {
            *out_left = rl - p_ox;
            *out_bottom = rb - p_oy;
            return 1;
        }
    }
    return 0;
}

static void sync_button_on_form(void *form) {
    if (!enabled || !game || !form) return;
    void *btn = delphi_find_ctrl(form, bstr_BtnCtrl());
    if (!btn) return;

    void *btn_parent = rd_ptr(btn, OFF_PARENT);
    void *map = delphi_find_ctrl(form, bstr_MapPanel());
    void *mapA = delphi_find_ctrl(form, bstr_MapPanelA());

    int have = 0;
    i32 outer_left = 0;
    i32 outer_bottom = 0;

    i32 l1 = 0, b1 = 0;
    if (get_ctrl_bounds_in_parent(map, btn_parent, &l1, &b1)) {
        outer_left = l1;
        outer_bottom = b1;
        have = 1;
    }
    i32 l2 = 0, b2 = 0;
    if (get_ctrl_bounds_in_parent(mapA, btn_parent, &l2, &b2)) {
        if (!have) {
            outer_left = l2;
            outer_bottom = b2;
            have = 1;
        } else {
            if (l2 < outer_left) outer_left = l2;
            if (b2 > outer_bottom) outer_bottom = b2;
        }
    }
    if (!have) return;

    i32 bw = rd_i32(btn, OFF_SIZE_X);
    i32 bh = rd_i32(btn, OFF_SIZE_Y);
    if (bw <= 0 || bw > 128) bw = 20;
    if (bh <= 0 || bh > 128) bh = 20;

    i32 nx = outer_left - bw - 2;
    i32 ny = outer_bottom - bh;
    if (nx < 0) nx = 0;
    if (ny < 0) ny = 0;
    delphi_set_pos(btn, nx, ny);
}

__attribute__((used)) static void __cdecl hook_after_layout(void *form) {
    sync_button_on_form(form);
}

NAKED static void hook_starmap_layout(void) {
    __asm__ volatile(
        "pushl %%eax\n\t"
        "call *%0\n\t"
        "movl (%%esp), %%eax\n\t"
        "pushl %%eax\n\t"
        "call _hook_after_layout\n\t"
        "addl $4, %%esp\n\t"
        "popl %%eax\n\t"
        "ret\n\t"
        :
        : "m"(g_orig_layout)
    );
}

static void install_vtable_hook(void) {
    if (g_hooked || !enabled || !game) return;
    u32 *slot = (u32 *)(game + RVA_VTABLE_STARMAP_LAYOUT);
    u32 expected = (u32)(game + RVA_STARMAP_LAYOUT_ORIG);
    if (*slot != expected) return;

    u32 old_prot = 0;
    if (!VirtualProtect((ptr)slot, 4, PAGE_EXECUTE_READWRITE, &old_prot)) return;
    g_orig_layout = *slot;
    *slot = (u32)&hook_starmap_layout;
    u32 dummy = 0;
    VirtualProtect((ptr)slot, 4, old_prot, &dummy);
    g_hooked = 1;
}

static void uninstall_vtable_hook(void) {
    if (!g_hooked || !game || !g_orig_layout) return;
    u32 *slot = (u32 *)(game + RVA_VTABLE_STARMAP_LAYOUT);
    if (*slot == (u32)&hook_starmap_layout) {
        u32 old_prot = 0;
        if (VirtualProtect((ptr)slot, 4, PAGE_EXECUTE_READWRITE, &old_prot)) {
            *slot = g_orig_layout;
            u32 dummy = 0;
            VirtualProtect((ptr)slot, 4, old_prot, &dummy);
        }
    }
    g_hooked = 0;
}

/* --- Exported API --- */

int FHDFindQuest_Init(void) {
    int rc = initGameBase();
    if (rc == 0) install_vtable_hook();
    return rc;
}

int FHDFindQuest_Probe(u8 *planet) {
    boardReward = 0;
    boardTarget = 0;
    if (!enabled || !game || boardBusy) return -2;
    if (!planet || !*(u8 **)(planet + 0x18)) return -1;
    if ((planet[0x74] > 4 && planet[0x74] != 7) || (*(u8 **)(planet + 0x18))[0x48] != 0) return -1;

    typedef ptr (*GetPlayer)(void);
    u8 *player = (u8 *)((GetPlayer)(game + RVA_GET_PLAYER))();
    if (!player) return -2;

    int checkBattle = 0;
    u8 *battleData = 0;
    u32 battleCount = 0;
    if (!player[0x6ac]) {
        i32 *forced = *(i32 **)(game + RVA_FORCED_BATTLE);
        if (!forced) return -2;
        checkBattle = (*forced < 0);
        if (checkBattle) {
            u8 **slot = *(u8 ***)(game + RVA_BATTLE_SLOT);
            if (!slot) return -2;
            battleData = *slot;
            if (battleData) battleCount = *(u32 *)(battleData - 4);
            if (battleCount > 4096u) return -2;
        }
    }
    for (u32 i = 0; i < battleCount; ++i)
        battleWeightsBuf[i] = *(u32 *)(battleData + i * 80 + 0x4c);

    u8 *savedPlanet = *(u8 **)(player + 0x1c);
    u8 *savedStar = *(u8 **)(player + 0x24);
    u8 offer[0x20];
    for (u32 i = 0; i < 0x20u; ++i) offer[i] = 0;
    u16 *message = 0;
    u32 *seed = (u32 *)(game + RVA_SEED);
    u32 savedSeed = *seed;

    ProbeFrame frame;
    __asm__ volatile("movl %%fs:0,%0" : "=r"(frame.previous));
    frame.handler = probeUnwind;
    frame.player = player;
    frame.savedPlanet = savedPlanet;
    frame.savedStar = savedStar;
    frame.seed = seed;
    frame.savedSeed = savedSeed;
    frame.message = &message;
    frame.battleData = battleData;
    frame.battleWeights = battleWeightsBuf;
    frame.battleCount = battleCount;

    boardBusy = 1;
    __asm__ volatile("movl %0,%%fs:0" : : "r"(&frame) : "memory");
    *(u8 **)(player + 0x1c) = planet;
    *(u8 **)(player + 0x24) = *(u8 **)(planet + 0x18);

    int battle = -1;
    if (checkBattle) {
        ptr arg = player;
        ptr selector = game + RVA_BATTLE_SELECTOR;
        __asm__ volatile("call *%1" : "+a"(arg) : "m"(selector) : "ecx", "edx", "memory", "cc");
        battle = (i32)arg;
    }

    int found = 0;
    if (battle < 0) {
        ptr arg = player;
        ptr target = offer;
        ptr result = &message;
        ptr generator = game + RVA_GENERATOR;
        __asm__ volatile("call *%3" : "+a"(arg), "+d"(target), "+c"(result)
                         : "m"(generator) : "memory", "cc");
        found = (u8)(u32)arg;
    }

    restoreContext(&frame);
    clearText(&message);
    __asm__ volatile("movl %0,%%fs:0" : : "r"(frame.previous) : "memory");
    boardBusy = 0;

    if (battle >= 0) return 5;
    if (!found || offer[0] > 4) return -1;
    boardReward = *(i32 *)(offer + 0x0c);
    boardTarget = *(u32 *)(offer + 0x10);
    return offer[0];
}

int FHDFindQuest_Reward(void) { return boardReward; }
u32 FHDFindQuest_Target(void) { return boardTarget; }

int FHDFindQuest_SyncPos(void) {
    if (initGameBase() != 0) return -1;
    install_vtable_hook();
    void *form = delphi_find_form(bstr_StarMap());
    if (form) {
        sync_button_on_form(form);
        return 1;
    }
    return 0;
}

int STDCALL DllMain(ptr module, u32 reason, ptr reserved) {
    (void)module;
    (void)reserved;
    if (reason == 1u) {
        if (initGameBase() == 0) install_vtable_hook();
    } else if (reason == 0u) {
        uninstall_vtable_hook();
    }
    return 1;
}
