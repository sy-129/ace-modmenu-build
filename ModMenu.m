// 儿子 MOD 悬浮窗 — com.survivor.acecn 1.6.0
#import <UIKit/UIKit.h>
#import <Foundation/Foundation.h>
#include <string.h>
#include <dlfcn.h>
#include <mach-o/dyld.h>
#include "inline_hook.h"
#include "offsets.h"

static void *(*p_domain_get)(void);
static void *(*p_domain_assembly_open)(void *, const char *);
static void *(*p_assembly_get_image)(void *);
static void *(*p_object_get_class)(void *);
static const char *(*p_class_get_name)(void *);
static void *(*p_class_get_fields)(void *, void **);
static const char *(*p_field_get_name)(void *);
static void *(*p_field_get_type)(void *);
static void *(*p_class_from_type)(void *);
static int32_t (*p_field_get_offset)(void *);

static void *g_base;

static void load_il2cpp(void) {
    p_domain_get           = dlsym(RTLD_DEFAULT, "il2cpp_domain_get");
    p_domain_assembly_open = dlsym(RTLD_DEFAULT, "il2cpp_domain_assembly_open");
    p_assembly_get_image   = dlsym(RTLD_DEFAULT, "il2cpp_assembly_get_image");
    p_object_get_class     = dlsym(RTLD_DEFAULT, "il2cpp_object_get_class");
    p_class_get_name       = dlsym(RTLD_DEFAULT, "il2cpp_class_get_name");
    p_class_get_fields     = dlsym(RTLD_DEFAULT, "il2cpp_class_get_fields");
    p_field_get_name       = dlsym(RTLD_DEFAULT, "il2cpp_field_get_name");
    p_field_get_type       = dlsym(RTLD_DEFAULT, "il2cpp_field_get_type");
    p_class_from_type      = dlsym(RTLD_DEFAULT, "il2cpp_class_from_type");
    p_field_get_offset     = dlsym(RTLD_DEFAULT, "il2cpp_field_get_offset");
}
static void *find_image_base(const char *needle) {
    for (uint32_t i = 0, n = _dyld_image_count(); i < n; i++) {
        const char *nm = _dyld_get_image_name(i);
        if (nm && strstr(nm, needle)) return (void *)_dyld_get_image_header(i);
    }
    return NULL;
}
static void *addr(unsigned long off) { return (void *)((uintptr_t)g_base + off); }

static BOOL kBigDamage = NO, kGodMode = NO, kNoCooldown = NO;
static __thread int g_bulletDepth = 0;

static BOOL isHeroVictim(void *component) {
    if (!component || !p_object_get_class || !p_field_get_offset) return NO;
    void *compCls = p_object_get_class(component);
    if (!compCls) return NO;
    void *it = NULL, *f;
    while ((f = p_class_get_fields(compCls, &it))) {
        void *ft = p_field_get_type(f);
        void *fc = ft ? p_class_from_type(ft) : NULL;
        const char *cn = fc ? p_class_get_name(fc) : NULL;
        if (!cn || strcmp(cn, "EntityCharacter")) continue;
        void *ent = *(void **)((char *)component + p_field_get_offset(f));
        if (!ent) return NO;
        void *ecls = p_object_get_class(ent);
        void *it2 = NULL, *f2;
        while ((f2 = p_class_get_fields(ecls, &it2))) {
            const char *fn = p_field_get_name(f2);
            if (!fn || !strcasestr(fn, "hero")) continue;
            void *ft2 = p_field_get_type(f2);
            void *c2 = ft2 ? p_class_from_type(ft2) : NULL;
            const char *tn = c2 ? p_class_get_name(c2) : NULL;
            if (!tn || (strcmp(tn, "Boolean") && strcmp(tn, "bool"))) continue;
            return (*(uint8_t *)((char *)ent + p_field_get_offset(f2))) ? YES : NO;
        }
        return NO;
    }
    return NO;
}

typedef void (*OnHitByBulletFn)(void *, void *);
static OnHitByBulletFn orig_OnHitByBullet;
static void my_OnHitByBullet(void *self, void *hurtInfo) {
    g_bulletDepth++;
    if (orig_OnHitByBullet) orig_OnHitByBullet(self, hurtInfo);
    g_bulletDepth--;
}

typedef long (*CalcDamageFn)(void *, void *, void *, bool *, bool *);
static CalcDamageFn orig_CalcDamage;
static long my_CalcDamage(void *self, void *a, void *b, bool *o3, bool *o4) {
    if (kBigDamage && g_bulletDepth > 0) {
        if (o3) *o3 = false;
        if (o4) *o4 = false;
        return DAMAGE_VALUE;
    }
    if (kGodMode && g_bulletDepth == 0 && isHeroVictim(self)) {
        if (o3) *o3 = false;
        if (o4) *o4 = false;
        return 0;
    }
    return orig_CalcDamage ? orig_CalcDamage(self, a, b, o3, o4) : 0;
}

typedef long (*HurtDeltaFn)(void *, void *, void *);
static HurtDeltaFn orig_HurtDelta;
static long my_HurtDelta(void *self, void *a, void *b) {
    if (kBigDamage && g_bulletDepth > 0) return DAMAGE_VALUE;
    return orig_HurtDelta ? orig_HurtDelta(self, a, b) : 0;
}

typedef void (*CooldownFn)(void *, ...);
static CooldownFn orig_cd[4];
static void my_cd(void *self, ...) { if (kNoCooldown) { if (orig_cd[0]) orig_cd[0](self); } }

static void install_hooks(void) {
    g_base = find_image_base("UnityFramework");
    if (!g_base) return;
    load_il2cpp();
    hook_install(addr(OFF_ON_HIT_BY_BULLET), (void *)my_OnHitByBullet, (void **)&orig_OnHitByBullet);
    hook_install(addr(OFF_CALC_DAMAGE),      (void *)my_CalcDamage,    (void **)&orig_CalcDamage);
    hook_install(addr(OFF_HURT_DELTA_HP),    (void *)my_HurtDelta,     (void **)&orig_HurtDelta);
    patch_ret(addr(OFF_COOLDOWN_1));
    patch_ret(addr(OFF_COOLDOWN_2));
    patch_ret(addr(OFF_COOLDOWN_3));
    patch_ret(addr(OFF_COOLDOWN_4));
}

static UIWindow *g_win;
static UIButton *g_fab;
static UIView *g_panel;

@interface SonMenu : NSObject <UIGestureRecognizerDelegate>
@end

@implementation SonMenu
- (void)panelSwitch:(UISwitch *)s {
    if (s.tag == 100) kBigDamage  = s.isOn;
    if (s.tag == 101) kGodMode    = s.isOn;
    if (s.tag == 102) kNoCooldown = s.isOn;
}
- (void)tapFab:(UITapGestureRecognizer *)g { g_panel.hidden = !g_panel.hidden; }
- (void)dragFab:(UIPanGestureRecognizer *)g {
    UIView *v = g.view;
    CGPoint p = [g translationInView:v.superview];
    v.center = CGPointMake(v.center.x + p.x, v.center.y + p.y);
    [g setTranslation:CGPointZero inView:v.superview];
}
- (void)dragPanel:(UIPanGestureRecognizer *)g {
    UIView *v = g.view;
    CGPoint p = [g translationInView:v.superview];
    v.center = CGPointMake(v.center.x + p.x, v.center.y + p.y);
    [g setTranslation:CGPointZero inView:v.superview];
}
- (void)build {
    UIWindow *w = [[UIWindow alloc] initWithFrame:[UIScreen mainScreen].bounds];
    w.windowLevel = UIWindowLevelAlert + 2;
    w.backgroundColor = [UIColor clearColor];
    w.rootViewController = [UIViewController new];
    w.hidden = NO;
    g_win = w;
    UIView *root = w.rootViewController.view;

    g_fab = [UIButton buttonWithType:UIButtonTypeCustom];
    g_fab.frame = CGRectMake(root.bounds.size.width - 66, 150, 48, 48);
    g_fab.layer.cornerRadius = 24;
    g_fab.backgroundColor = [UIColor colorWithRed:0.95 green:0.3 blue:0.6 alpha:0.92];
    [g_fab setTitle:@"儿" forState:UIControlStateNormal];
    g_fab.titleLabel.font = [UIFont boldSystemFontOfSize:20];
    [g_fab addGestureRecognizer:[[UITapGestureRecognizer alloc] initWithTarget:self action:@selector(tapFab:)]];
    [g_fab addGestureRecognizer:[[UIPanGestureRecognizer alloc] initWithTarget:self action:@selector(dragFab:)]];
    [root addSubview:g_fab];

    g_panel = [[UIView alloc] initWithFrame:CGRectMake(18, 130, 252, 198)];
    g_panel.backgroundColor = [UIColor colorWithWhite:0.06 alpha:0.9];
    g_panel.layer.cornerRadius = 14;
    g_panel.layer.borderWidth = 1;
    g_panel.layer.borderColor = [UIColor colorWithRed:1 green:0.45 blue:0.65 alpha:0.9].CGColor;
    [g_panel addGestureRecognizer:[[UIPanGestureRecognizer alloc] initWithTarget:self action:@selector(dragPanel:)]];

    UILabel *t = [[UILabel alloc] initWithFrame:CGRectMake(14, 8, 224, 24)];
    t.text = @"儿子 MOD · 爸爸专属";
    t.textColor = [UIColor colorWithRed:1 green:0.62 blue:0.78 alpha:1];
    t.font = [UIFont boldSystemFontOfSize:15];
    [g_panel addSubview:t];

    NSArray *names = @[@"子弹一刀 99999999", @"无敌（非子弹伤害清零）", @"技能 / 开火 无冷却"];
    for (int i = 0; i < 3; i++) {
        UILabel *l = [[UILabel alloc] initWithFrame:CGRectMake(14, 40 + i * 42, 168, 30)];
        l.text = names[i];
        l.textColor = UIColor.whiteColor;
        l.font = [UIFont systemFontOfSize:12];
        [g_panel addSubview:l];
        UISwitch *s = [[UISwitch alloc] initWithFrame:CGRectMake(182, 42 + i * 42, 51, 31)];
        s.tag = 100 + i;
        s.onTintColor = [UIColor colorWithRed:0.9 green:0.25 blue:0.55 alpha:1];
        [s addTarget:self action:@selector(panelSwitch:) forControlEvents:UIControlEventValueChanged];
        [g_panel addSubview:s];
    }
    UILabel *tip = [[UILabel alloc] initWithFrame:CGRectMake(14, 170, 224, 20)];
    tip.text = @"关掉开关立刻恢复原样";
    tip.textColor = [UIColor colorWithWhite:0.62 alpha:1];
    tip.font = [UIFont systemFontOfSize:11];
    [g_panel addSubview:tip];
    [root addSubview:g_panel];
}
@end

static SonMenu *g_menu;

__attribute__((constructor)) static void ModMenuInit(void) {
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, (int64_t)(2.5 * NSEC_PER_SEC)), dispatch_get_main_queue(), ^{
        @try {
            install_hooks();
            g_menu = [SonMenu new];
            [g_menu build];
        } @catch (NSException *e) {
        }
    });
}
