/*
 * RMREG.H - Activation and test-drive library of The Rumor Mill 1.1.
 */

#define UNREG    -1                /* reginfo.status: test drive running   */
#define EXPIRED   0                /*   test drive over                    */
#define REGISTRD  1                /*   registered                         */

#define CODELEN   8                /* digits in an activation code         */
#define CODSIZ    (CODELEN+1)      /* same, with the terminator            */

struct reginfo {                   /* what the module needs to know        */
     int status;                   /* +0x00 UNREG, EXPIRED or REGISTRD     */
     int day;                      /* +0x02 day of the test drive          */
     int limit;                    /* +0x04 length of the test drive       */
     char regno[CODSIZ];           /* +0x06 code from the message file     */
     char key[UIDSIZ];             /* +0x0F key of the test-drive record   */
     char spare[UIDSIZ];           /* +0x2D unused                         */
};

extern struct reginfo *reginfo;

BTVFILE *opnreg(char *filnam,int reclen,char *prodno,int regmsg,char *demokey,
     int mixed);
