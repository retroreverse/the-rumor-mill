/*
 * RMREG.C - Activation and test-drive library of The Rumor Mill 1.1.
 *
 * Checks the activation code of the message file, and keeps the length of
 * the test drive in a scrambled record of the module's own data file.  The
 * file has a Btrieve owner name, so it is opened here with a copy of the
 * routines in the developer kit's PLBTVSTF.C.
 */

#include "gcomm.h"
#include "majorbbs.h"
#include "plstuff.h"

#include "rmreg.h"

#define MAXDEMO  30                /* longest test drive accepted          */
#define FLDSIZ   8                 /* width of a number in the record      */
#define NUMFMT   "%8ld"            /*   and its format                     */
#define SCRSTRT  UIDSIZ            /* the record is scrambled from here    */

                                   /* numbers in the record, after its key */
#define STRTFLD  0                 /*   first day (^ product number)       */
#define LASTFLD  8                 /*   last day used (^ product number)   */
#define DAYSFLD  16                /*   days used (^ GSBL number)          */
#define SYSFLD   24                /*   first day (^ GSBL number)          */

#define OWNSIZ   10                /* size of the owner name buffer        */
#define KEYBUF   64                /* size of the STAT key buffer          */

#define BOPEN    0                 /* Btrieve operations                   */
#define BSTAT    15
#define BOWNER   29
#define BTRVINT  0x7B              /* Btrieve's interrupt vector           */
#define BTRVOFS  0x33              /*   and its handler's offset           */
#define GETVECT  0x3500            /* DOS function: get interrupt vector   */
#define DOSINT   0x21
#define BTRVID   24950             /* interface id for Btrieve calls       */

struct filspc {                    /* Btrieve STAT: file specification     */
     int reclen;
     int pagsiz;
     int numofx;
     long numofr;
     int flags;
     int reserved;
     int unupag;
};

struct keyspc {                    /* Btrieve STAT: key specification      */
     int keypos;
     int keylen;
     int flags;
     long numofk;
     int dontcare;
     long reserved;
};
#define ANOSEG   0x10              /* keyspc.flags: another segment follows*/

struct statbf {                    /* Btrieve STAT: whole reply            */
     struct filspc fs;
     struct keyspc ks[SEGMAX];
     char altcol[265];
};
#define GPBP ((struct statbf *)gpbptr)

struct btvdat {                    /* Btrieve parameter block, INT 7Bh     */
     int datbufoff;
     int datbufseg;
     int dbflen;
     int posp38off;
     int posp38seg;
     int posblkoff;
     int posblkseg;
     int funcno;
     int keyoff;
     int keyseg;
     char keylen;
     char keyno;
     int statptoff;
     int statptseg;
     int magic;
};

struct reginfo *reginfo;           /* result, for the module               */
static char *demorec;              /* test-drive record                    */
static int demolen;                /* length of its key                    */
static char *ownptr;               /* real-mode buffer for the owner name  */
static struct btvblk *bb;          /* file being opened                    */
static char *gpbptr;               /* general purpose buffer               */
static int gpbseg;                 /*   real-mode segment                  */
static int *statusptr;             /* Btrieve's status code                */
static int statusseg;              /*   real-mode segment                  */
static int lastlen;                /* length of the last record read       */
static struct btvdat *btvdatptr;   /* Btrieve parameter block              */
static int btvdatseg;              /*   real-mode segment                  */
int oldimsk;                       /* interrupt mask before DosBlockIntr() */
static char *regstg;               /* activation code, as configured       */
static int limit;                  /* length of the test drive, in days    */
static int expired;                /* test drive over?                     */
static int daysused;               /* days of the test drive used          */
static long product;               /* product number                       */
static long curday;                /* today, as cofdat()                   */
static char regcode[CODSIZ];       /* activation code, copied              */
static char actcode[CODSIZ];       /* activation code of this system       */

int ownseg=0;                      /* real-mode segment of ownptr          */
static int opnmode=PRIMBV;         /* Btrieve file-open mode               */
static char *owner="00000000\0";   /* owner name of the data file          */

int setown(void);
int chkcode(int mixed,char *prodno);
struct btvblk *opnfil(char *filnam,int maxlen);
void filerr(char *who);
int longkey(void);
void growbuf(int size);
void alcreal(int size,int *seg,char **sel);
int callbtv(int funcno,int datbufseg,int keyseg,int keyno,int rlen);
void realint(int inum,REGS16 *regs);

/*
 * Open the module's data file and find out the activation status.
 * The status goes to *reginfo; the test-drive record is created or updated
 * if the module is not registered.
 * Original address: 0002:0000.
 */
BTVFILE *
opnreg(
char *filnam,                      /* name of the data file                */
int reclen,                        /* its record length                    */
char *prodno,                      /* product number, and days as digits   */
int regmsg,                        /* message number of the activation code*/
char *demokey,                     /* key of the test-drive record         */
int mixed)                         /* mix the product number into the code?*/
{
     int i;
     char strtstg[FLDSIZ+2],laststg[FLDSIZ+2];
     char daysstg[FLDSIZ+2],sysstg[FLDSIZ+2];
     BTVFILE *regbb;
     char limstg[3];

     expired=0;
     regstg=stgopt(regmsg);
     strcpy(regcode,regstg);
     reginfo=(struct reginfo *)alcmem(sizeof(struct reginfo));
     reginfo->status=EXPIRED;
     reginfo->day=0;
     reginfo->limit=0;
     setmem(reginfo->regno,CODSIZ,0);
     strcpy(reginfo->regno,regcode);
     product=atol(prodno);
     limstg[0]=prodno[0];
     limstg[1]=prodno[6];
     limstg[2]='\0';
     limit=atoi(limstg);
     chkcode(mixed,prodno);
     strcpy(owner,actcode);
     regbb=opnfil(filnam,reclen);
     setbtv(regbb);
     callbtv(BOWNER,setown(),setown(),opnmode,strlen(actcode));
     setmem(owner,CODSIZ,0);
     demorec=malloc(reclen);
     setmem(reginfo->key,UIDSIZ,0);
     memcpy(reginfo->key,demokey,UIDSIZ-1);
     if (cntrbtv() == 0L) {
          setmem(demorec,reclen,0);
          strcpy(demorec,reginfo->key);
          sprintf(demorec+demolen,NUMFMT,curday^product);
          sprintf(&demorec[demolen+LASTFLD],NUMFMT,curday^product);
          sprintf(&demorec[demolen+DAYSFLD],NUMFMT,atol(bturno)^1L);
          sprintf(&demorec[demolen+SYSFLD],NUMFMT,atol(bturno)^curday);
          for (i=SCRSTRT ; i < reclen ; i++) {
               if (demorec[i] != '\0') {
                    demorec[i]+=i;
               }
          }
          insbtv(demorec);
     }
     acqbtv(demorec,reginfo->key,0);
     for (i=SCRSTRT ; i < reclen ; i++) {
          if (demorec[i] != '\0') {
               demorec[i]-=i;
          }
     }
     strncpy(strtstg,demorec+demolen,FLDSIZ);
     strtstg[FLDSIZ]='\0';
     strncpy(laststg,&demorec[demolen+LASTFLD],FLDSIZ);
     laststg[FLDSIZ]='\0';
     strncpy(daysstg,&demorec[demolen+DAYSFLD],FLDSIZ);
     daysstg[FLDSIZ]='\0';
     strncpy(sysstg,&demorec[demolen+SYSFLD],FLDSIZ);
     sysstg[FLDSIZ]='\0';
     daysused=atoi(daysstg)^atoi(bturno);
     if (!chkcode(mixed,prodno)) {
          if ((atol(laststg)^product) != curday) {
               sprintf(&demorec[demolen+LASTFLD],NUMFMT,curday^product);
               daysused++;
               sprintf(&demorec[demolen+DAYSFLD],NUMFMT,atol(bturno)^daysused);
               sprintf(&demorec[demolen+SYSFLD],NUMFMT,atol(sysstg));
               for (i=SCRSTRT ; i < reclen ; i++) {
                    if (demorec[i] != '\0') {
                         demorec[i]+=i;
                    }
               }
               updbtv(demorec);
          }
          if ((atol(strtstg)^product) > curday
           || curday-(atol(strtstg)^product) > limit
           || daysused > limit
           || (atol(sysstg)^atol(bturno)) != (atol(strtstg)^product)) {
               expired=1;
               reginfo->status=EXPIRED;
          }
     }
     else {
          reginfo->status=REGISTRD;
     }
     if (!chkcode(mixed,prodno) && !expired) {
          reginfo->status=UNREG;
     }
     if (MAXDEMO-limit < 0) {
          reginfo->status=EXPIRED;
          clsbtv(regbb);
     }
     reginfo->day=daysused;
     reginfo->limit=limit;
     return(regbb);
}

/*
 * Copy the owner name to real-mode memory; return its segment.
 * Original address: 0002:05D9.
 */
int
setown(void)
{
     if (ownseg == 0) {
          alcreal(OWNSIZ,&ownseg,&ownptr);
     }
     strcpy(ownptr,owner);
     return(ownseg);
}

/*
 * Compute this system's activation code, from the registration number of
 * the GSBL, and compare it with the configured one.
 * Original address: 0002:0615.
 */
int
chkcode(
int mixed,                         /* mix the product number into the code?*/
char *prodno)                      /* product number, as text              */
{
     int i,j;
     char digit[2],sumstg[3],numstg[OWNSIZ];
     int codedig,prodig;

     setmem(actcode,CODSIZ,'0');
     setmem(numstg,CODSIZ,0);
     strcpy(numstg,l2as(atol(bturno)^product));
     for (j=CODELEN,i=strlen(numstg) ; i > -1 ; j--,i--) {
          actcode[j]=numstg[i];
     }
     curday=cofdat(today());
     if (mixed == 1) {
          for (i=0 ; i < CODELEN ; i++) {
               digit[0]=actcode[i];
               digit[1]='\0';
               codedig=atoi(digit);
               digit[0]=prodno[i];
               digit[1]='\0';
               prodig=atoi(digit);
               setmem(sumstg,sizeof(sumstg),0);
               itoa(codedig+prodig,sumstg,10);
               actcode[i]=sumstg[strlen(sumstg)-1];
          }
     }
     if (sameas(regcode,actcode)) {
          return(1);
     }
     else {
          return(0);
     }
}

/*
 * Open a Btrieve file: opnbtv() of PLBTVSTF.C, without its setbtv().
 * Original address: 0002:0758.
 */
struct btvblk *
opnfil(
char *filnam,                      /* name of file to open                 */
int maxlen)                        /* maximum length of recs in file       */
{
     int tptr;

     if (statusptr == NULL) {
          alcreal(sizeof(int),&statusseg,(char **)&statusptr);
          alcreal(sizeof(struct btvdat),&btvdatseg,(char **)&btvdatptr);
     }
     alcreal(sizeof(struct btvblk),&tptr,(char **)&bb);
     bb->realseg=tptr;

     bb->filnam=malloc(strlen(filnam)+1);
     strcpy(bb->filnam,filnam);
     bb->reclen=maxlen;
     alcreal(maxlen,&bb->dataseg,&bb->data);
     growbuf(strlen(filnam)+1);
     strcpy(gpbptr,filnam);
     if (callbtv(BOPEN,setown(),gpbseg,opnmode,bb->reclen) != 0) {
          filerr("OPEN");
     }
     alcreal(longkey(),&bb->keyseg,&bb->key);
     return(bb);
}

/*
 * Stop the system with a Btrieve error.
 * Original address: 0002:08A6.
 */
void
filerr(char *who)
{
     char buff[40];

     sprintf(buff,"%s ERROR %d",who,status);
     catastro("BTRIEVE %s ON FILE \"%s\"",buff,bb->filnam);
}

/*
 * Get the key lengths of the current file; return the longest, plus 1.
 * Also note the length of the first key segment.
 * Original address: 0002:08F3.
 */
int
longkey(void)
{
     static int kbfseg=0;
     int i,keyno,klen,maxofa;
     char *tmp;

     if (kbfseg == 0) {
          alcreal(KEYBUF,&kbfseg,&tmp);
     }
     growbuf(sizeof(struct statbf));
     if (callbtv(BSTAT,gpbseg,kbfseg,0,sizeof(struct statbf)) != 0) {
          filerr("STAT");
     }
     maxofa=0;
     demolen=GPBP->ks[0].keylen;
     for (i=0,keyno=0 ; keyno < GPBP->fs.numofx ; i++,keyno++) {
          klen=GPBP->ks[i].keylen;
          while (GPBP->ks[i].flags&ANOSEG) {
               klen+=GPBP->ks[++i].keylen;
          }
          bb->keylns[keyno]=klen;
          if (klen > maxofa) {
               maxofa=klen;
          }
     }
     return(maxofa+1);
}

/*
 * Make sure that the general purpose buffer is big enough.
 * Original address: 0002:09B8.
 */
void
growbuf(int size)
{
     static int gpbsiz=0;

     if (size > gpbsiz) {
          if (gpbsiz > 0) {
               free(gpbptr);
          }
          alcreal(size,&gpbseg,&gpbptr);
          gpbsiz=size;
     }
}

/*
 * Allocate real-mode memory; make both its segment and a selector.
 * Original address: 0002:09FB.
 */
void
alcreal(int size,int *seg,char **sel)
{
     SEL pmsel;
     int rv;

     DosBlockIntr();
     if ((rv=DosAllocRealSeg((ULONG)size,(PUSHORT)seg,&pmsel)) != 0) {
          DosUnblockIntr();
          catastro("REAL-MODE MEMORY POOL EXHAUSTED (rv=%d, %d bytes)",rv,size);
     }
     DosUnblockIntr();
     *sel=MK_FP(pmsel,0);
     return;
}

/*
 * Issue a Btrieve command; return its status.
 * Original address: 0002:0A57.
 */
int
callbtv(
int funcno,                        /* operation                            */
int datbufseg,                     /* real-mode segment of the data        */
int keyseg,                        /*   and of the key                     */
int keyno,                         /* key number, or mode                  */
int rlen)                          /* length of the data                   */
{
     REGS16 eclregs;
     static int btrvup=0,alrcat=0;

     if (!btrvup) {
          memset(&eclregs,0,sizeof(REGS16));
          eclregs.ax=GETVECT+BTRVINT;
          realint(DOSINT,&eclregs);
          if (eclregs.bx != BTRVOFS) {
               if (alrcat) {
                    return(0);
               }
               alrcat=1;
               catastro("Run BTRIEVE first, before running The Major BBS!");
          }
          btrvup=1;
     }
     btvdatptr->datbufoff=0;
     btvdatptr->datbufseg=datbufseg;
     btvdatptr->dbflen=rlen;
     btvdatptr->posp38off=38;
     btvdatptr->posp38seg=bb->realseg;
     btvdatptr->posblkoff=0;
     btvdatptr->posblkseg=bb->realseg;
     btvdatptr->funcno=funcno;
     btvdatptr->keyoff=0;
     btvdatptr->keyseg=keyseg;
     btvdatptr->keylen=(char)255;
     btvdatptr->keyno=(char)keyno;
     btvdatptr->statptoff=0;
     btvdatptr->statptseg=statusseg;
     *statusptr=0;
     btvdatptr->magic=BTRVID;
     memset(&eclregs,0,sizeof(REGS16));
     eclregs.dx=0;
     eclregs.ds=btvdatseg;
     realint(BTRVINT,&eclregs);
     lastlen=btvdatptr->dbflen;
     return(status=*statusptr);
}

/*
 * Issue a real-mode interrupt.
 * Original address: 0002:0BB1.
 */
void
realint(int inum,REGS16 *regs)
{
     DosRealIntr(inum,regs,0L,0);
}

/*
 * DosBlockIntr() and DosUnblockIntr(), at 0002:0BD4 and 0002:0BE6, are the
 * developer kit's, from PLSTUFF.C.  They are linked from RMIRQ.ASM, or with
 * "build.py --sdk-irq" compiled here from the kit's own text.
 */
#ifdef SDKIRQ
#include "sdkirq.c"
#endif
