/*
 * RM.C - The Rumor Mill v1.1 for The Major BBS 6.2x (DOS), by Starphire
 *        Technologies Group.
 *
 * Users in the Entertainment Teleconference spread anonymous rumors with
 * the commands of SPERMMSG.MSG.  SPERM.DAT records who said what, and the
 * module's menu searches it.
 * HANDOFF.md records the toolchain and the byte-identical rebuild contract.
 */

#include "gcomm.h"
#include "majorbbs.h"
#ifndef GCWINNT
#include "plstuff.h"
#endif

#include "spermmsg.h"              /* message numbers, from SPERMMSG.MSG   */
#include "rmreg.h"

#define VERSION  "1.1"
#define PRODNO   "04761279"        /* product number and test-drive length */
#define DEMOKEY  "~!@#$%^&*~!@#$%^&*~!@#$%^&*~!@#$%^&*~!@#$%^&*~!@#$%^&*~!@#$"
#define DEMOREC  "~!@#$%^&*~!@#$%^&*~!@#$%^&*~!"    /* DEMOKEY, as stored  */

#define RECSIZ   400               /* SPERM.DAT record length              */
#define FMTSIZ   80                /* size of a rumor's introduction       */
#ifdef GCWINNT
#define TXTSIZ   (RECSIZ-1-2*UIDSIZ-2*sizeof(short)-FMTSIZ)
#else
#define TXTSIZ   (RECSIZ-1-2*UIDSIZ-2*sizeof(int)-FMTSIZ)  /* and its text */
#endif
#define MAXMSG   500               /* messages searched for LASTMSG        */
#define LASTMSG  "Last Rumor"      /* text of the message after the rumors */
#define DAYLIM   365               /* most days that rumors can be kept    */

#define SELSTP   8                 /* selectors are this far apart         */

                                   /* SPERM.DAT keys                       */
#define UIDKEY   0                 /*   user-id                            */
#define CMDKEY   1                 /*   rumor command                      */
#define DATKEY   2                 /*   date                               */

                                   /* messages of one rumor, from RUMOR1   */
#define RUMCMD   0                 /*   command that starts it             */
#define RUMKEY   1                 /*   key required                       */
#define RUMBAD   2                 /*   to the user: nothing said          */
#define RUMOBAD  3                 /*   to the others: nothing said        */
#define RUMGOOD  4                 /*   introduction of the rumor          */
#define RUMSTEP  5                 /*   messages per rumor                 */

#define CRSTS    3                 /* injected status: a line was entered  */
#ifdef GCWINNT
#define TLCTALK  -2                /* galtele.dll talking substate         */
#else
#define TLCTALK  1                 /* teleconference substate: talking     */
#endif

                                   /* substates (usrptr->substt)           */
#define SSENTRY  0                 /*   show the menu                      */
#define SSMENU   1                 /*   menu selection                     */
#define SSUSER   2                 /*   which user-id                      */
#define SSCMD    3                 /*   which command                      */
#define SSALL    4                 /*   all rumors                         */
#define SSUSRDY  10                /*   days back, for a user-id           */
#define SSCMDDY  11                /*   days back, for a command           */
#define SSALLDY  12                /*   days back, for all                 */
#define SSCMDLS  60                /*   listing a command's rumors         */
#define SSALLLS  61                /*   listing all rumors                 */
#define SSUSRLS  62                /*   listing a user's rumors            */

#ifdef GCWINNT
#pragma pack(push, 1)
#endif
struct rumor {                     /* SPERM.DAT record; also the search    */
     char userid[UIDSIZ];          /* +0x00 who said it                    */
     char command[UIDSIZ];         /* +0x1E command used                   */
#ifdef GCWINNT
     short date;                   /* +0x3C cofdat() date, or days back    */
     short time;                   /* +0x3E packed time                    */
#else
     int date;                     /* +0x3C cofdat() date, or days back    */
     int time;                     /* +0x3E packed time                    */
#endif
     char intro[FMTSIZ];           /* +0x40 introduction                   */
     char text[TXTSIZ];            /* +0x90 what was said                  */
};
#ifdef GCWINNT
#pragma pack(pop)
typedef char rm_rumor_size_check[(sizeof(struct rumor) == 399) ? 1 : -1];
#endif

#ifdef GCWINNT
int nt_tlc_same_channel(int u1,int u2);
#else
struct tlc {                       /* start of the teleconference's struct */
     int flags;                    /* +0x00 user flags                     */
     int paged;                    /* +0x02 intervals since last paged     */
     int swchan;                   /* +0x04 channel switches in interval   */
     int blinkc;                   /* +0x06 intervals since sysop paged    */
     unsigned channel;             /* +0x08 channel number in use          */
};

extern struct tlc *tlclst;         /* from GALETL.DLL                      */
#endif

#define rumrec   ((struct rumor *)rumbb->data)
#ifndef GCWINNT
#define tlcoff(unum) ((struct tlc *)ptrtile(tlclst,unum))
#endif
#define daysago  (cofdat(today())-rumoff(usrnum)->date)

void EXPORT init__rm(void);
int rumstt(void);
int rumcmd(void);
int rumglo(void);
struct rumor *rumoff(int unum);
int haverec(int keynum);
void shwrum(void);
void getdays(void);
void shwreg(void);
void rumdla(char *userid);
void rumfin(void);
void rummcu(void);

struct module rumormill={          /* module interface block               */
     "",                           /*    description for main menu         */
     NULL,                         /*    user logon supplemental routine   */
     rumstt,                       /*    input routine if selected         */
     dfsthn,                       /*    status-input routine if selected  */
     NULL,                         /*    "injoth" routine for this module  */
     NULL,                         /*    user logoff supplemental routine  */
     NULL,                         /*    hangup (lost carrier) routine     */
     rummcu,                       /*    midnight cleanup routine          */
     rumdla,                       /*    delete-account routine            */
     rumfin                        /*    finish-up (sys shutdown) routine  */
};

#ifdef GCWINNT
MSGFILE *rummb;                    /* message file block                   */
#else
FILE *rummb;                       /* message file block                   */
#endif
BTVFILE *rumbb;                    /* SPERM.DAT file block                 */
int rumstn;                        /* our module number                    */
int maxdays;                       /* days to keep a rumor (MAXDAYS)       */
struct rumor *rumusr;              /* first per-channel record             */
char *recbuf;                      /* record under construction            */
int tlcstn;                        /* teleconference's module number       */
int endrum;                        /* message number of LASTMSG            */
char *rumkey;                      /* key to use the module (RMKEY)        */
char *tlcnam;                      /* teleconference's module name (TELCON)*/
int rumsel;                        /* selector of the per-channel records  */

/*
 * Initialize the module.
 */
void EXPORT
init__rm(void)
{
     int i;

     usrnum=-2;
     rummb=opnmsg("spermmsg.mcv");
     stzcpy(rumormill.descrp,gmdnam("sperm.MDF"),MNMSIZ);
     rumstn=register_module(&rumormill);
#ifdef GCWINNT
     rumusr=(struct rumor *)alcmem(nterms*sizeof(struct rumor));
#else
     rumsel=pltile((long)nterms*sizeof(struct rumor),0,sizeof(struct rumor),
                   sizeof(struct rumor));
     rumusr=MK_FP(rumsel,0);
#endif
     recbuf=alcmem(RECSIZ);
     for (i=0 ; i < nterms ; i++) {
          setmem(rumoff(i),sizeof(struct rumor),0);
     }
     setmem(recbuf,RECSIZ,0);
     rumbb=opnreg("sperm.dat",RECSIZ,PRODNO,REGNUM,DEMOKEY,0);
     shwreg();
     tlcstn=-1;
     tlcnam=stgopt(TELCON);
     tlcstn=findmod(tlcnam);
     globalcmd(rumglo);
     for (i=0 ; i < MAXMSG ; i++) {
          if (sameas(getmsg(i),LASTMSG)) {
               endrum=i;
               break;
          }
     }
     rumkey=stgopt(RMKEY);
     maxdays=numopt(MAXDAYS,1,DAYLIM);
}

/*
 * Handle a line of input from a user in the module.
 * Dispatch on the user's substate; return 0 to leave the module.
 * The listing states show one record, then inject a status to come back.
 */
int
rumstt(void)
{
     int i,j,rc;
     char name[UIDSIZ];

     if (reginfo->status == EXPIRED) {
          prf("\rRumor Mill Test Drive is over, ask your Sysop to Register "
              "his copy.\r");
          outprf(usrnum);
          return(0);
     }
     if (!haskey(rumkey)) {
          prfmsg(NOUSE);
          outprf(usrnum);
          return(0);
     }
     setmbk(rummb);
     setbtv(rumbb);
     switch (usrptr->substt) {
     case SSENTRY:
          prfmsg(CLSCN);
          prfmsg(LOOKWCH);
          usrptr->substt=SSMENU;
          break;
     case SSMENU:
          if (margc == 0) {
               usrptr->substt=SSENTRY;
               btuinj(usrnum,CRSTS);
               break;
          }
          switch (toupper(margv[0][0])) {
          case '1':
               prfmsg(ENTID);
               btumil(usrnum,UIDSIZ);
               usrptr->substt=SSUSER;
               break;
          case '2':
               prfmsg(ENTCMD);
               btumil(usrnum,UIDSIZ);
               usrptr->substt=SSCMD;
               break;
          case '3':
               btumil(usrnum,UIDSIZ);
               usrptr->substt=SSALL;
               btuinj(usrnum,CRSTS);
               break;
          case '4':
               prfmsg(HELPRM);
               for (i=RUMOR1 ; i < endrum ; i+=RUMSTEP) {
                    if (haskey(stgopt(i+RUMKEY))) {
                         j=i+RUMGOOD;
                         prf(getmsg(j));
                         prf(spr("  (%s)\r",getmsg(i)));
                    }
               }
               usrptr->substt=SSENTRY;
               break;
          case 'X':
               rstbtv();
               rstmbk();
               return(0);
          default:
               usrptr->substt=SSENTRY;
               btuinj(usrnum,CRSTS);
               break;
          }
          break;
     case SSUSER:
          if (sameas(input,"X")) {
               clrxrf();
               usrptr->substt=SSENTRY;
               btuinj(usrnum,CRSTS);
               break;
          }
          rc=hdluid(input);
          if (rc == UIDCAL) {
               usrptr->substt=SSUSER;
               btuinj(usrnum,CRSTS);
          }
          else if (rc == UIDFND) {
               stzcpy(rumoff(usrnum)->userid,uidxrf.userid,UIDSIZ);
               i=haverec(UIDKEY);
               if (i) {
                    prfmsg(NUMDAYS);
                    usrptr->substt=SSUSRDY;
               }
               else {
                    usrptr->substt=SSENTRY;
               }
          }
          else if (rc == UIDPMT) {
               usrptr->substt=SSUSER;
               prfmsg(ENTID);
          }
          break;
     case SSCMD:
          if (sameas(input,"X")) {
               usrptr->substt=SSENTRY;
               btuinj(usrnum,CRSTS);
               break;
          }
          stzcpy(name,strlwr(margv[0]),UIDSIZ);
          name[0]=toupper(name[0]);
          stzcpy(rumoff(usrnum)->userid,name,UIDSIZ);
          i=haverec(CMDKEY);
          if (i) {
               prfmsg(NUMDAYS);
               usrptr->substt=SSCMDDY;
          }
          else {
               usrptr->substt=SSENTRY;
          }
          break;
     case SSALL:
          prfmsg(NUMDAYS);
          usrptr->substt=SSALLDY;
          break;
     case SSUSRDY:
          if (sameas(input,"X")) {
               usrptr->substt=SSENTRY;
               btuinj(usrnum,CRSTS);
               break;
          }
          getdays();
          prfmsg(LOKUSR,rumoff(usrnum)->userid,rumoff(usrnum)->date);
          if (alobtv(NULL,DATKEY)) {
               if (daysago >= rumrec->date || sameas(DEMOREC,rumrec->userid)
                || !sameas(rumoff(usrnum)->userid,rumrec->userid)) {
                    while (qnxbtv()) {
                         gcrbtv(NULL,DATKEY);
                         if (daysago < rumrec->date
                          && !sameas(DEMOREC,rumrec->userid)
                          && sameas(rumoff(usrnum)->userid,rumrec->userid)) {
                              i=1;
                              break;
                         }
                    }
               }
               else {
                    i=1;
               }
               if (i) {
                    shwrum();
               }
          }
          if (!i) {
               prfmsg(NORECF);
               usrptr->substt=SSENTRY;
               prfmsg(ENDOFR);
               break;
          }
          if (qnxbtv()) {
               usrptr->substt=SSUSRLS;
               btuinj(usrnum,CRSTS);
          }
          else {
               usrptr->substt=SSENTRY;
               prfmsg(ENDOFR);
          }
          break;
     case SSCMDDY:
          if (sameas(input,"X")) {
               usrptr->substt=SSENTRY;
               btuinj(usrnum,CRSTS);
               break;
          }
          getdays();
          prfmsg(LOKCOM,rumoff(usrnum)->userid,rumoff(usrnum)->date);
          i=0;
          if (alobtv(NULL,DATKEY)) {
               if (daysago >= rumrec->date || sameas(DEMOREC,rumrec->userid)
                || !sameas(rumoff(usrnum)->userid,rumrec->command)) {
                    while (qnxbtv()) {
                         gcrbtv(NULL,DATKEY);
                         if (daysago < rumrec->date
                          && !sameas(DEMOREC,rumrec->userid)
                          && sameas(rumoff(usrnum)->userid,rumrec->command)) {
                              i=1;
                              break;
                         }
                    }
               }
               else {
                    i=1;
               }
               if (i) {
                    shwrum();
               }
          }
          if (!i) {
               prfmsg(NORECF);
               usrptr->substt=SSENTRY;
               prfmsg(ENDOFR);
               break;
          }
          if (qnxbtv()) {
               usrptr->substt=SSCMDLS;
               btuinj(usrnum,CRSTS);
          }
          else {
               usrptr->substt=SSENTRY;
               prfmsg(ENDOFR);
          }
          break;
     case SSALLDY:
          if (sameas(input,"X")) {
               usrptr->substt=SSENTRY;
               btuinj(usrnum,CRSTS);
               break;
          }
          getdays();
          prfmsg(LOKALL,rumoff(usrnum)->date);
          i=0;
          if (alobtv(NULL,DATKEY)) {
               if (daysago >= rumrec->date || sameas(DEMOREC,rumrec->userid)) {
                    while (qnxbtv()) {
                         gcrbtv(NULL,DATKEY);
                         if (daysago < rumrec->date
                          && !sameas(DEMOREC,rumrec->userid)) {
                              i=1;
                              break;
                         }
                    }
               }
               else {
                    i=1;
               }
               if (i) {
                    shwrum();
               }
          }
          if (!i) {
               prfmsg(NORECF);
               usrptr->substt=SSENTRY;
               prfmsg(ENDOFR);
               break;
          }
          if (qnxbtv()) {
               usrptr->substt=SSALLLS;
               btuinj(usrnum,CRSTS);
          }
          else {
               usrptr->substt=SSENTRY;
               prfmsg(ENDOFR);
          }
          break;
     case SSCMDLS:
          gcrbtv(NULL,DATKEY);
          if (daysago < rumrec->date && !sameas(DEMOREC,rumrec->userid)
           && sameas(rumoff(usrnum)->userid,rumrec->command)) {
               shwrum();
          }
          if (qnxbtv()) {
               usrptr->substt=SSCMDLS;
               btuinj(usrnum,CRSTS);
          }
          else {
               usrptr->substt=SSENTRY;
               prfmsg(ENDOFR);
          }
          break;
     case SSALLLS:
          gcrbtv(NULL,DATKEY);
          if (daysago < rumrec->date && !sameas(DEMOREC,rumrec->userid)) {
               shwrum();
          }
          if (qnxbtv()) {
               usrptr->substt=SSALLLS;
               btuinj(usrnum,CRSTS);
          }
          else {
               usrptr->substt=SSENTRY;
               prfmsg(ENDOFR);
          }
          break;
     case SSUSRLS:
          gcrbtv(NULL,DATKEY);
          if (daysago < rumrec->date && !sameas(DEMOREC,rumrec->userid)
           && sameas(rumoff(usrnum)->userid,rumrec->userid)) {
               shwrum();
          }
          if (qnxbtv()) {
               usrptr->substt=SSUSRLS;
               btuinj(usrnum,CRSTS);
          }
          else {
               usrptr->substt=SSENTRY;
               prfmsg(ENDOFR);
          }
          break;
     }
     outprf(usrnum);
     rstbtv();
     rstmbk();
     return(1);
}

/*
 * Look up the first word of the input among the rumor commands.
 * Return the first message number of the rumor, or 0 if there is none or
 * the user lacks its key.
 */
int
rumcmd(void)
{
     int i;

     for (i=RUMOR1 ; i < endrum ; i+=RUMSTEP) {
          if (strlen(getmsg(i)) >= 1 && sameas(getmsg(i),margv[0])
           && haskey(stgopt(i+RUMKEY))) {
               return(i);
          }
     }
     return(0);
}

/*
 * Global command handler: spread a rumor in the user's teleconference
 * channel and record it.  Return 1 if the input was a rumor command.
 */
int
rumglo(void)
{
     int cmd,len;
     char name[UIDSIZ];

     if (reginfo->status != EXPIRED) {
          setmbk(rummb);
          setbtv(rumbb);
          cmd=0;
          if (margc >= 1 && usrptr->state == tlcstn
           && usrptr->substt == TLCTALK) {
               cmd=rumcmd();
          }
          if (cmd) {
               if (margc == 1) {
                    prfmsg(cmd+RUMOBAD,usaptr->userid);
                    for (othusn=0 ; othusn < nterms ; othusn++) {
#ifdef GCWINNT
                         othusp=usroff(othusn);
                         if (othusp->state == tlcstn
                          && othusn != usrnum && othusp->substt == TLCTALK
                          && nt_tlc_same_channel(usrnum,othusn)) {
                              injoth();
                         }
#else
                         othusp=&user[othusn];
                         if (othusp->state == tlcstn
                          && tlcoff(othusn)->channel == tlcoff(usrnum)->channel
                          && othusn != usrnum && othusp->substt == TLCTALK) {
                              injoth();
                         }
#endif
                    }
                    clrprf();
                    prfmsg(cmd+RUMBAD);
                    outprf(usrnum);
                    clrprf();
                    rstbtv();
                    rstmbk();
                    return(1);
               }
               if (margc >= 2) {
                    len=strlen(margv[0]);
                    rstrin();
                    clrprf();
                    prfmsg(cmd+RUMGOOD);
                    prf(input+len);
                    prf("\r");
                    outprf(usrnum);
                    for (othusn=0 ; othusn < nterms ; othusn++) {
#ifdef GCWINNT
                         othusp=usroff(othusn);
                         if (othusp->state == tlcstn
                          && othusn != usrnum && othusp->substt == TLCTALK
                          && nt_tlc_same_channel(usrnum,othusn)) {
                              injoth();
                         }
#else
                         othusp=&user[othusn];
                         if (othusp->state == tlcstn
                          && tlcoff(othusn)->channel == tlcoff(usrnum)->channel
                          && othusn != usrnum && othusp->substt == TLCTALK) {
                              injoth();
                         }
#endif
                    }
                    stzcpy(rumoff(usrnum)->userid,usaptr->userid,UIDSIZ);
                    rumoff(usrnum)->date=cofdat(today());
                    rumoff(usrnum)->time=now();
                    stzcpy(name,strlwr(getmsg(cmd)),UIDSIZ);
                    name[0]=toupper(name[0]);
                    stzcpy(rumoff(usrnum)->command,name,UIDSIZ);
                    strcpy(rumoff(usrnum)->intro,getmsg(cmd+RUMGOOD));
                    strcpy(rumoff(usrnum)->text,input+len);
                    memcpy(recbuf,rumoff(usrnum),sizeof(struct rumor));
                    insbtv(recbuf);
                    clrprf();
                    rstbtv();
                    rstmbk();
                    return(1);
               }
          }
          rstbtv();
          rstmbk();
     }
     return(0);
}

/*
 * Return a channel's record: its search, or the rumor it is spreading.
 */
struct rumor *
rumoff(int unum)
{
#ifdef GCWINNT
     return(&rumusr[unum]);
#else
     return(MK_FP(rumsel+unum*SELSTP,0));
#endif
}

/*
 * Tell the user whether the database has the user-id or command searched
 * for.  Return 1 if it does; else back to the menu and 0.
 */
int
haverec(int keynum)
{
     if (qeqbtv(rumoff(usrnum)->userid,keynum)) {
          prfmsg(UINDB,rumoff(usrnum)->userid);
          return(1);
     }
     prfmsg(NOTINDB,rumoff(usrnum)->userid);
     usrptr->substt=SSENTRY;
     return(0);
}

/*
 * Show the current record.
 */
void
shwrum(void)
{
     prfmsg(SHWDTH,rumrec->intro,rumrec->userid,nctime(rumrec->time),
            ncdate(datofc(rumrec->date)),rumrec->text);
}

/*
 * Read the number of days to search back, at least 1.
 */
void
getdays(void)
{
     rumoff(usrnum)->date=1;
     if (margc) {
          rumoff(usrnum)->date=atoi(margv[0]);
     }
     if (rumoff(usrnum)->date < 1) {
          rumoff(usrnum)->date=1;
     }
}

/*
 * Report the activation status to the audit trail.
 */
void
shwreg(void)
{
     switch (reginfo->status) {
     case UNREG:
          shocst(spr("Unregistered Rumor Mill V%s!",VERSION),"");
          shocst("Rumor Mill Test Drive in effect"," ");
          shocst(spr("R.M. Test Drive Day %d of %d",reginfo->day,
                     reginfo->limit),"");
          break;
     case EXPIRED:
          shocst("Your Rumor Mill Test Drive is over!"," ");
          break;
     case REGISTRD:
          shocst(spr("Reg %s Rumor Mill V%s!",reginfo->regno,VERSION),"");
          break;
     default:
          break;
     }
}

/*
 * Delete the rumors of a deleted account.
 */
void
rumdla(char *userid)
{
     setbtv(rumbb);
     while (acqbtv(NULL,userid,UIDKEY)) {
          delbtv();
     }
     rstbtv();
}

/*
 * Close the files at shutdown.
 */
void
rumfin(void)
{
     setbtv(rumbb);
     clsbtv(rumbb);
     rstbtv();
     setmbk(rummb);
     clsmsg(rummb);
     rstmbk();
}

/*
 * Nightly cleanup: delete the rumors older than MAXDAYS.
 */
void
rummcu(void)
{
     setbtv(rumbb);
     if (alobtv(NULL,DATKEY)) {
          if (cofdat(today())-maxdays > rumrec->date
           && !sameas(DEMOREC,rumrec->userid)) {
               delbtv();
          }
     }
     while (qnxbtv()) {
          gcrbtv(NULL,DATKEY);
          if (cofdat(today())-maxdays > rumrec->date
           && !sameas(DEMOREC,rumrec->userid)) {
               delbtv();
          }
     }
     rstbtv();
}
