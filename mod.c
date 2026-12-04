/* son MOD v2 - pure C, no Apple headers. */
typedef unsigned char u8;
typedef unsigned int u32;
typedef long i64;
typedef unsigned long long u64;
typedef void* PTR;
typedef PTR id_;
typedef PTR SEL_;
typedef PTR Class_;
typedef struct { double x, y, w, h; } CGRect;

#define OFF_CALC  0x64C5DE8UL
#define OFF_DELTA 0x67480C4UL
#define OFF_CD1   0x6BB4108UL
#define OFF_CD2   0x6BB4190UL
#define OFF_CD3   0x6BB42F4UL
#define OFF_CD4   0x6BB438CUL
#define BULLET_LO 0x64B70E4UL
#define BULLET_HI 0x64B9A00UL
#define DMG       99999999LL

extern id_ objc_getClass(const char*);
extern SEL_ sel_registerName(const char*);
extern id_ objc_msgSend(id_, SEL_, ...);
extern Class_ objc_allocateClassPair(Class_, const char*, unsigned long);
extern void objc_registerClassPair(Class_);
extern u8 class_addMethod(Class_, SEL_, void(*)(void), const char*);
extern PTR memcpy(PTR, const void*, unsigned long);
extern unsigned int mach_task_self_ asm("mach_task_self_");
extern int vm_protect(unsigned int, unsigned long long, unsigned long long, int, int);
extern u32 _dyld_image_count(void);
extern PTR _dyld_get_image_header(u32);
extern const char* _dyld_get_image_name(u32);
extern u64 dispatch_time(u64, i64);
extern void dispatch_after_f(u64, PTR, PTR, void(*)(PTR));
extern PTR dispatch_get_main_queue(void);

static SEL_ S_(const char* s) { return sel_registerName(s); }
static id_ C_(const char* c) { return objc_getClass(c); }
static id_ m0(id_ o, const char* s) { return ((id_(*)(id_, SEL_))objc_msgSend)(o, S_(s)); }
static id_ m1(id_ o, const char* s, id_ a) { return ((id_(*)(id_, SEL_, id_))objc_msgSend)(o, S_(s), a); }
static id_ m1d(id_ o, const char* s, double a) { return ((id_(*)(id_, SEL_, double))objc_msgSend)(o, S_(s), a); }
static id_ m4d(id_ o, const char* s, double a, double b, double c, double d) {
    return ((id_(*)(id_, SEL_, double, double, double, double))objc_msgSend)(o, S_(s), a, b, c, d);
}
static id_ mrect(id_ o, const char* s, CGRect r) { return ((id_(*)(id_, SEL_, CGRect))objc_msgSend)(o, S_(s), r); }
static void v1(id_ o, const char* s, id_ a) { ((void(*)(id_, SEL_, id_))objc_msgSend)(o, S_(s), a); }
static void v1d(id_ o, const char* s, double a) { ((void(*)(id_, SEL_, double))objc_msgSend)(o, S_(s), a); }
static void v1b(id_ o, const char* s, u8 a) { ((void(*)(id_, SEL_, u8))objc_msgSend)(o, S_(s), a); }
static void v3(id_ o, const char* s, id_ a, SEL_ b, u64 c) {
    ((void(*)(id_, SEL_, id_, SEL_, u64))objc_msgSend)(o, S_(s), a, b, c);
}
static u8 b0(id_ o, const char* s) { return ((u8(*)(id_, SEL_))objc_msgSend)(o, S_(s)); }
static id_ NS(const char* c) { return m1(m0(C_("NSString"), "alloc"), "initWithUTF8String:", (id_)c); }

static volatile int kBig = 0, kGod = 0, kCd = 0;
static PTR g_base = 0;
static u32 g_orig_calc[4], g_orig_delta[4];
static int g_patched = 0, g_cd_patched = 0;

static void poke(PTR dst, const void* src, unsigned long n) {
    u64 page = ((u64)dst) & ~0x3FFFULL;
    u64 end = (((u64)dst) + n + 0x3FFFULL) & ~0x3FFFULL;
    if (vm_protect(mach_task_self_, page, end - page, 0, 1 | 2 | 0x10) != 0) return;
    memcpy(dst, src, n);
    vm_protect(mach_task_self_, page, end - page, 0, 1 | 4);
}

static int in_bullet_path(void) {
    u64 fp = (u64)__builtin_frame_address(0);
    for (int i = 0; i < 24; i++) {
        if (fp < 0x1000) break;
        u64 next = *(u64*)fp;
        u64 lr = *(u64*)(fp + 8);
        if (g_base && lr >= (u64)g_base + BULLET_LO && lr < (u64)g_base + BULLET_HI) return 1;
        if (next <= fp) break;
        fp = next;
    }
    return 0;
}

typedef i64 (*CalcFn)(PTR, PTR, PTR, u8*, u8*);
static CalcFn o_calc;
static i64 my_calc(PTR s, PTR a, PTR b, u8* o3, u8* o4) {
    if (kBig && in_bullet_path()) { if (o3) *o3 = 0; if (o4) *o4 = 0; return DMG; }
    if (kGod && !in_bullet_path()) { if (o3) *o3 = 0; if (o4) *o4 = 0; return 0; }
    return o_calc ? o_calc(s, a, b, o3, o4) : 0;
}
typedef i64 (*DeltaFn)(PTR, PTR, PTR);
static DeltaFn o_delta;
static i64 my_delta(PTR s, PTR a, PTR b) {
    if (kBig && in_bullet_path()) return DMG;
    return o_delta ? o_delta(s, a, b) : 0;
}

static void write_jump(PTR target, PTR repl) {
    u32 code[4];
    code[0] = 0x58000050u;
    code[1] = 0xD61F0200u;
    *(u64*)&code[2] = (u64)repl;
    poke(target, code, 16);
}
static void apply_patch(void) {
    if (!g_base) return;
    if (kBig || kGod) {
        if (!g_patched) {
            write_jump((PTR)((u64)g_base + OFF_CALC), (PTR)my_calc);
            write_jump((PTR)((u64)g_base + OFF_DELTA), (PTR)my_delta);
            g_patched = 1;
        }
    } else if (g_patched) {
        poke((PTR)((u64)g_base + OFF_CALC), g_orig_calc, 16);
        poke((PTR)((u64)g_base + OFF_DELTA), g_orig_delta, 16);
        g_patched = 0;
    }
    u32 reti = 0xD65F03C0u;
    unsigned long offs[4] = { OFF_CD1, OFF_CD2, OFF_CD3, OFF_CD4 };
    for (int i = 0; i < 4; i++) {
        PTR p = (PTR)((u64)g_base + offs[i]);
        if (kCd && !g_cd_patched) poke(p, &reti, 4);
        if (kCd) g_cd_patched = 1;
    }
}

static void on_big(id_ self, SEL_ c, id_ sw) { (void)self; (void)c; kBig = b0(sw, "isOn"); apply_patch(); }
static void on_god(id_ self, SEL_ c, id_ sw) { (void)self; (void)c; kGod = b0(sw, "isOn"); apply_patch(); }
static void on_cd(id_ self, SEL_ c, id_ sw)  { (void)self; (void)c; kCd  = b0(sw, "isOn"); apply_patch(); }

static id_ lab(id_ p, double x, double y, double w, double h, const char* t, double fs) {
    CGRect r; r.x = x; r.y = y; r.w = w; r.h = h;
    id_ l = mrect(m0(C_("UILabel"), "alloc"), "initWithFrame:", r);
    v1(l, "setText:", NS(t));
    v1(l, "setTextColor:", m0(C_("UIColor"), "whiteColor"));
    v1(l, "setFont:", m1d(C_("UIFont"), "systemFontOfSize:", fs));
    v1(p, "addSubview:", l);
    return l;
}
static void sw_(id_ p, id_ tgt, const char* act, double x, double y) {
    CGRect r; r.x = x; r.y = y; r.w = 51; r.h = 31;
    id_ s = mrect(m0(C_("UISwitch"), "alloc"), "initWithFrame:", r);
    v1b(s, "setOn:", 0);
    v1(s, "setOnTintColor:", m4d(C_("UIColor"), "colorWithRed:green:blue:alpha:", 0.9, 0.25, 0.55, 1.0));
    v3(s, "addTarget:action:forControlEvents:", tgt, S_(act), (u64)(1u << 14));
    v1(p, "addSubview:", s);
}
static void build_ui(PTR ctx) {
    (void)ctx;
    CGRect f; f.x = 0; f.y = 0; f.w = 1000; f.h = 2000;
    id_ win = mrect(m0(C_("UIWindow"), "alloc"), "initWithFrame:", f);
    v1d(win, "setWindowLevel:", 2100.0);
    v1(win, "setBackgroundColor:", m0(C_("UIColor"), "clearColor"));
    id_ vc = m0(m0(C_("UIViewController"), "alloc"), "init");
    v1(win, "setRootViewController:", vc);
    v1b(win, "setHidden:", 0);
    id_ root = m0(vc, "view");
    CGRect pr; pr.x = 18; pr.y = 140; pr.w = 250; pr.h = 200;
    id_ pan = mrect(m0(C_("UIView"), "alloc"), "initWithFrame:", pr);
    v1(pan, "setBackgroundColor:", m4d(C_("UIColor"), "colorWithWhite:alpha:", 0.06, 0.9, 0, 0));
    v1d(m0(pan, "layer"), "setCornerRadius:", 14.0);
    v1(root, "addSubview:", pan);
    lab(pan, 14, 8, 220, 22, "son MOD v2", 15);
    lab(pan, 14, 40, 170, 26, "bullet 99999999", 12);
    lab(pan, 14, 80, 170, 26, "god (incoming=0)", 12);
    lab(pan, 14, 120, 170, 26, "no cooldown", 12);
    Class_ hc = objc_allocateClassPair(C_("NSObject"), "SonH", 0);
    if (!hc) return;
    class_addMethod(hc, S_("onBig:"), (void(*)(void))on_big, "v@:@");
    class_addMethod(hc, S_("onGod:"), (void(*)(void))on_god, "v@:@");
    class_addMethod(hc, S_("onCd:"),  (void(*)(void))on_cd,  "v@:@");
    objc_registerClassPair(hc);
    id_ h = m0(m0(hc, "alloc"), "init");
    sw_(pan, h, "onBig:", 180, 42);
    sw_(pan, h, "onGod:", 180, 82);
    sw_(pan, h, "onCd:",  180, 122);
}

static PTR find_base(void) {
    u32 n = _dyld_image_count();
    for (u32 i = 0; i < n; i++) {
        const char* nm = _dyld_get_image_name(i);
        if (!nm) continue;
        const char* k = "UnityFramework";
        for (const char* a = nm; *a; a++) {
            const char* x = a; const char* y = k; int ok = 1;
            while (*y) { if (*x != *y) { ok = 0; break; } x++; y++; }
            if (ok) return _dyld_get_image_header(i);
        }
    }
    return 0;
}
__attribute__((constructor)) static void mod_init(void) {
    g_base = find_base();
    if (!g_base) return;
    memcpy(g_orig_calc, (PTR)((u64)g_base + OFF_CALC), 16);
    memcpy(g_orig_delta, (PTR)((u64)g_base + OFF_DELTA), 16);
    dispatch_after_f(dispatch_time(0, 3000000000LL), dispatch_get_main_queue(), 0, build_ui);
}
