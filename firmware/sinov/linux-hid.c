#include <errno.h>
#include <fcntl.h>
#include <linux/input.h>
#include <linux/reboot.h>
#include <linux/uhid.h>
#include <poll.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mount.h>
#include <sys/reboot.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <unistd.h>
#include "tavsif.h"
static void mod(const char *n) { char p[64]; snprintf(p, 64, "/m/%s.ko", n); int f = open(p, O_RDONLY); if (syscall(SYS_finit_module, f, "", 0)) printf("modul %s: %s\n", n, strerror(errno)); close(f); }
static void javob(int u, int ms) {
    struct pollfd p = {u, POLLIN, 0};
    while (poll(&p, 1, ms) > 0) {
        struct uhid_event e; if (read(u, &e, sizeof e) <= 0) return;
        if (e.type == UHID_GET_REPORT) {
            printf("  yadro soʻradi: feature hisobot %u\n", e.u.get_report.rnum);
            struct uhid_event a = {0}; a.type = UHID_GET_REPORT_REPLY; a.u.get_report_reply.id = e.u.get_report.id; a.u.get_report_reply.size = 2; a.u.get_report_reply.data[0] = e.u.get_report.rnum; a.u.get_report_reply.data[1] = 1; if (write(u, &a, sizeof a) < 0) perror("javob");
        } else if (e.type == UHID_SET_REPORT) { struct uhid_event a = {0}; a.type = UHID_SET_REPORT_REPLY; a.u.set_report_reply.id = e.u.set_report.id; if (write(u, &a, sizeof a) < 0) perror("set"); }
    }
}
static int yarat(const char *nom, const unsigned char *d, int n) {
    int u = open("/dev/uhid", O_RDWR); struct uhid_event e = {0}; e.type = UHID_CREATE2; strcpy((char *)e.u.create2.name, nom); memcpy(e.u.create2.rd_data, d, n); e.u.create2.rd_size = n; e.u.create2.bus = BUS_USB; e.u.create2.vendor = 0x303a; e.u.create2.product = 0x4004;
    if (write(u, &e, sizeof e) < 0) perror("create"); javob(u, 700); return u;
}
static void yub(int u, const unsigned char *d, int n) { struct uhid_event e = {0}; e.type = UHID_INPUT2; e.u.input2.size = n; memcpy(e.u.input2.data, d, n); if (write(u, &e, sizeof e) < 0) perror("input"); usleep(20000); }
static int ev[16], nev;
static void och(void) {
    for (int i = nev; i < 16; ++i) {
        char p[32], nom[128] = "", dr[128] = "", l[256]; snprintf(p, 32, "/dev/input/event%d", i); int f = open(p, O_RDONLY | O_NONBLOCK); if (f < 0) break; ev[nev++] = f;
        ioctl(f, EVIOCGNAME(128), nom); unsigned char pr[4] = {0}, tur[4] = {0}; ioctl(f, EVIOCGPROP(4), pr); ioctl(f, EVIOCGBIT(0, 4), tur);
        snprintf(p, 32, "/sys/class/input/event%d", i); snprintf(l, 256, "/sys/class/input/event%d/device/device/driver", i); int k = readlink(l, dr, 127); if (k > 0) dr[k] = 0; char *s = strrchr(dr, '/');
        printf(" event%d «%s» drayver %s%s%s%s\n", i, nom, s ? s + 1 : "?", pr[0] & 2 ? ", DIRECT (sensorli ekran)" : "", tur[0] & 4 ? ", REL (sichqoncha)" : "", tur[0] & 8 ? ", ABS" : "");
        struct input_absinfo a; if (tur[0] & 8) { int kod[] = {ABS_X, ABS_MT_SLOT, ABS_MT_POSITION_X, ABS_MT_POSITION_Y, ABS_MT_TRACKING_ID}; const char *n[] = {"X", "SLOT", "MT_X", "MT_Y", "TRACKING"}; for (int q = 0; q < 5; ++q) if (!ioctl(f, EVIOCGABS(kod[q]), &a)) printf("    %s %d..%d", n[q], a.minimum, a.maximum); printf("\n"); }
    }
}
static void oqi(const char *nima) {
    printf(" %s:", nima); struct input_event e;
    for (int i = 0; i < nev; ++i) while (read(ev[i], &e, sizeof e) == sizeof e) if (e.type != EV_SYN && e.type != EV_MSC) printf(" [%d] %s/%d=%d", i, e.type == EV_KEY ? "KEY" : e.type == EV_REL ? "REL" : e.type == EV_ABS ? "ABS" : "?", e.code, e.value);
    printf("\n");
}
int main(void) {
    setvbuf(stdout, 0, _IONBF, 0); mkdir("/dev", 0755); mkdir("/proc", 0755); mkdir("/sys", 0755); mount("d", "/dev", "devtmpfs", 0, 0); mount("p", "/proc", "proc", 0, 0); mount("s", "/sys", "sysfs", 0, 0);
    int c = open("/dev/console", O_RDWR); dup2(c, 0); dup2(c, 1); dup2(c, 2); printf("\n=== BOSHLANDI\n");
    mod("hid"); mod("evdev"); mod("hid-generic"); mod("hid-multitouch"); mod("uhid");
    int k = yarat("Poko Dok klaviatura", kKeyboard, sizeof kKeyboard); int m = yarat("Poko Dok sichqoncha", kMouse, sizeof kMouse); int t = yarat("Poko Dok sensor", kTouch, sizeof kTouch); usleep(300000); och();
    unsigned char kb[8] = {8, 0, 5}, z[8] = {0}; yub(k, kb, 8); yub(k, z, 8); oqi("META+B");
    unsigned char m1[] = {1, 1, 0, 0, 0, 0}, m2[] = {1, 0, 0, 0, 0, 0}, m3[] = {1, 0, 0x81, 7, 0, 0}, m4[] = {1, 0, 0, 0, 0xFF, 0}; yub(m, m1, 6); yub(m, m2, 6); oqi("chap bosish"); yub(m, m3, 6); oqi("siljish -127,7"); yub(m, m4, 6); oqi("gʻildirak -1");
    struct { unsigned u; const char *n; } M[] = {{0xE9, "ovoz +"}, {0xEA, "ovoz -"}, {0xCD, "ijro"}, {0xB5, "keyingi"}, {0xB6, "oldingi"}, {0x223, "bosh ekran"}, {0x224, "orqaga"}, {0x221, "qidiruv"}};
    for (int i = 0; i < 8; ++i) { unsigned char a[] = {2, M[i].u & 255, M[i].u >> 8}, b[] = {2, 0, 0}; yub(m, a, 3); yub(m, b, 3); oqi(M[i].n); }
    for (int i = 1; i <= 3; ++i) { unsigned char a[] = {3, i}, b[] = {3, 0}; yub(m, a, 2); yub(m, b, 2); oqi(i == 1 ? "system POWER" : i == 2 ? "system SLEEP" : "system WAKE"); }
    unsigned char t1[] = {1, 1, 0, 0x00, 0x40, 0x00, 0x20, 1}, t2[] = {1, 1, 0, 0x00, 0x50, 0x00, 0x20, 1}, t3[] = {1, 0, 0, 0x00, 0x50, 0x00, 0x20, 1}; yub(t, t1, 8); oqi("barmoq tegdi 16384,8192"); yub(t, t2, 8); oqi("surildi 20480"); yub(t, t3, 8); oqi("koʻtarildi"); yub(t, t1, 8); yub(t, t3, 8); oqi("yana tegish");
    printf("=== TUGADI\n"); sync(); reboot(LINUX_REBOOT_CMD_POWER_OFF); for (;;) pause();
}
