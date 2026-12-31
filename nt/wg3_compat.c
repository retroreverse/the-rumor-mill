/* Worldgroup 3.x NT compatibility wrappers for The Rumor Mill (SPERM.DLL). */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "gcomm.h"
#include "majorbbs.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Select the DFA block for subsequent Btrieve operations. */
void setbtv(DFAFILE *fp) { dfaSetBlk(fp); }
/* Restore the previously selected DFA block. */
void rstbtv(void) { dfaRstBlk(); }
/* Close the DFA block that backs an open Btrieve file. */
void clsbtv(DFAFILE *fp) { dfaClose(fp); }
/* Insert a new fixed-length record through DFA. */
void insbtv(void *buf) { dfaInsert(buf); }
/* Update the current DFA record from the supplied buffer. */
void updbtv(void *buf) { dfaUpdate(buf); }
/* Delete the current record through DFA. */
void delbtv(void) { dfaDelete(); }
/* Count the records in the active DFA file. */
unsigned long cntrbtv(void) { return dfaCountRec(); }
/* Position the DFA cursor equal to the key without copying a record. */
int qeqbtv(void *key, int knum) { return dfaQueryEQ(key, knum); }
/* Move to the next indexed record without copying it. */
int qnxbtv(void) { return dfaQueryNX(); }
/* Read the current record into the supplied buffer using the given key. */
void gcrbtv(void *buf, int knum) { dfaAbsRec(buf, knum); }
/* Try to fetch an exact key match into the caller's buffer. */
int acqbtv(void *buf, void *key, int knum) { return dfaAcqEQ(buf, key, knum); }
/* Try to read the record at the low end of the index through DFA. */
int alobtv(void *buf, int knum) { return dfaAcqLO(buf, knum); }

/*
 * Check whether two channels are in the same Worldgroup 3.x NT Teleconference
 * channel by resolving GALTELE.DLL's C API dynamically at runtime.
 * CHANINFO begins with m_strName[], so tlcChannelGetFirst/Next yield channel
 * name pointers directly. Falls back to same-module broadcast if unavailable.
 */
typedef const char *(*tlc_chan_first_fn)(void);
typedef const char *(*tlc_chan_next_fn)(void);
typedef int (*tlc_user_in_chan_fn)(const char *userid, const char *channel);

static tlc_chan_first_fn p_tlc_first = NULL;
static tlc_chan_next_fn p_tlc_next = NULL;
static tlc_user_in_chan_fn p_tlc_in_chan = NULL;
static int tlc_resolved = 0;

static void resolve_galtele(void)
{
    HMODULE hmod;

    if (tlc_resolved) {
        return;
    }
    hmod = GetModuleHandleA("GALTELE.DLL");
    if (hmod == NULL) {
        return;
    }
    p_tlc_first = (tlc_chan_first_fn)GetProcAddress(hmod, "_tlcChannelGetFirst");
    p_tlc_next = (tlc_chan_next_fn)GetProcAddress(hmod, "_tlcChannelGetNext");
    p_tlc_in_chan = (tlc_user_in_chan_fn)GetProcAddress(hmod, "_tlcUserInChannel");
    tlc_resolved = 1;
}

int nt_tlc_same_channel(int u1, int u2)
{
    const char *uid1;
    const char *uid2;
    const char *ch;

    resolve_galtele();
    if (!p_tlc_first || !p_tlc_next || !p_tlc_in_chan) {
        return 1;
    }
    uid1 = uacoff(u1)->userid;
    uid2 = uacoff(u2)->userid;
    for (ch = p_tlc_first(); ch != NULL; ch = p_tlc_next()) {
        if (p_tlc_in_chan(uid1, ch)) {
            return p_tlc_in_chan(uid2, ch) ? 1 : 0;
        }
    }
    return 0;
}

#ifdef __cplusplus
}
#endif
