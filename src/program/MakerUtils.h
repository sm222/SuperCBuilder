#ifndef  MAKE_UTILS_H
# define MAKE_UTILS_H

# include "node.h"
# include "../dataType.h"
# include "../utils.h"
# include "fileType.h"
# include <fcntl.h>
# include "scb.h"
# include <stdarg.h>

# define ENDL(c)    ((c == '\n') || (c == '\0'))
# define NEWLINE(c) ((c == '\n'))

# define FLIPERROR(error) ((error ? error : error * -1))

# define TOKENSIZE 1
# define TOKENS_LIST "\\%!"

# define NO_CONFIG_FILE \
"no config file found, do you want to generate one?"

# define CONFIG_FILE_QUESTION \
"[c] continue | [g] generate config file | else stop"

# define WITCH_FILE \
"multiple config were files found, select which one should be used :"

# define MULT_COMPILE_RULES \
"scb: multiple compile rules defined, there can only be one\n"

# define UNKNOWN_TYPE \
"scb: %s file type unknown\n"

# define ERROR_FILE \
"error while parsing\ncode was [%d]\n"

enum {
  L_unknown  = -1,
  L_empty    =  0,
  L_comment  =  1,
  L_var      =  2,
  L_varValue =  3,
  L_varDef   =  4,
  L_invalid  =  5,
};



enum {
  makefile =  0,
  sh       =  1,
  cmake    =  2,
  notype   = -1,
};

# define EXTRACTVAR_TOC '!'

static const char* const buildFileLanguage[] = {
  "Makefile:#",
  "sh:#",
  "cmake:#",
  "?:#",
  0x0,
};

typedef struct s_outVar {
  struct s_outVar* next;
  char*            name;
} t_outVar;

static const char* const reservedVarNames[] = {
  "CC",
  "CXX",
  "NAME",
  "NAMEX",
  "CFLAGS",
  "CXXFLAGS",
  "ING",
  "DEP",
  "PROG",
  "LIB",
  "DLIB",
  "SHELL",
  "CLEAN",
  0x0,
};

//ar rcs

/*
! no tokens can ever be put in those string
! getValue from readVariableName will not follow token if
! the default value is read
*/
static const char* const reserveVarNameDefaultValue[] = {
  "cc",                   // cc
  "c++",                  // cxx
  "",                     // name
  "",                     // namex
  "-Wall -Werror -Wextra",// ccflags
  "-Wall -Werror -Wextra",// cxxflags
  "",                     // ing
  "",                     // dep
  "",                     // prog
  "",                     // lib
  "",                     // dlib
  "sh",                   // shell
  "",                     // clean
  0x0,
};

typedef enum {
  Vcc,
  Vcxx,
  Vname,
  Vnamex,
  VCFLAGS,
  VCXXFLAGS,
  Ving,
  Vdep,
  Vprog,
  Vlib,
  Vdlib,
  Vshell,
  Vclean,
} e_reservedVarNames;

//3 os, start at 0 in keyWords
# define NUMBER_OF_OS 3

static const char* const keyWords[] = {
  "P_LINUX",
  "P_WINDOWS",
  "P_MACOS",
  //
  "T_LINUX",
  "T_WINDOWS",
  "T_MACOS",
  //
  "ENV_",
  "SHELL",
  "SHELL_END",
  "ROOT",
  "LOG",
  "DEV",
  "T_WEB",
  "T_TARGET",
  "+", //%_+ and var name
  0x0,
};


//*Static Library
// ar rcs name|namex files
//
//Shared (Dynamic) 
//gcc -c -fPIC mylib.c -o mylib.o
//gcc -shared -o libmylib.so mylib.o
//
//* https://www.geeksforgeeks.org/c/how-do-i-create-a-library-in-c/

enum {
  k_p_linux   = 0,
  k_p_windows = 1,
  k_p_macos   = 2,
  // - - - - -=- -
  k_t_linux   = 3,
  k_t_windows = 4,
  k_t_macos   = 5,
  // - - - - -=- -
  k_env       = 6,
  k_shell     = 7,
  k_shell_end = 8,
  k_root      = 9,
  k_log       = 10,
  k_dev       = 11,
  k_t_web     = 12,
  k_t_target  = 13,
  k_var       = 14,
};



# define MAX_VAR_NAME_LEN (PATH_MAX * 4)

typedef struct configValue {
  int      fd;
  char*    name;
  char**   rawData;
  char     buffer[MAX_VAR_NAME_LEN];
} t_configValue;


typedef struct s_reserveVar {
  size_t size; //? set size too reserveVarName
  bool  varValue[sizeof(reservedVarNames) / sizeof(char*)];
} t_reserveVar;

typedef void  (*shellCall)   (void*, ssize_t*);
typedef void  (*shellCallEnd)(void*, ssize_t*);
typedef size_t(*summonVar)   (void*, ssize_t*, const char* const var);

# define MAX_MSG_LEN MAXPATHLEN

typedef struct {
  bool          isOpen;
  bool          cpp;
  int           fd;
  t_SCB*        scb;
  short         target; // linux, windows, mac
  int           outputType;
  char*         workingDirectory;
  char*         config[PATH_MAX];
  t_outVar*     outVar;
  //
  t_reserveVar  var;
  t_configValue configFile;
  shellCall     shellFt;
  shellCall     shellEndFt;
  //
  summonVar     summonVarFt;
  //
  char          msg[MAX_MSG_LEN];
  ssize_t       msgLen;
} outFileData;

outFileData  makerSetup(t_SCB* in, int mode);
int          makerStart(outFileData* data);
int          runOutFile(outFileData* data);

int          checkIfFileValid(outFileData* data);
int          checkVar(outFileData* data);


int          superStrcmp(const char* s1, const char* s2, size_t n);

short        printNl(const int fd);
size_t       output(int fd, const char* s, ...);
size_t       scbHeader(outFileData* data, const char* comment, const char* uName, const char* pName, const char* fType);
bool         testIsIgnore(const char* name, const char* list);

const char*  findCommentFromType(int type);


void         extractVar(const char* l, size_t start, size_t *end, char const sep);

t_outVar*    makeOutVarLast(const char* name, t_outVar** list);
void         freeOutVar(t_outVar** list);
void         printOutVar(t_outVar* head);
ssize_t      addTo(char* to, const char* line, ssize_t* curentLen);
ssize_t      addToc(char* to, char c, size_t curentLen);


const char*  readVariableName(outFileData* data, e_reservedVarNames name);
//
size_t       getValue(outFileData* data, ssize_t* total, const size_t start, const char* name);

bool         newFile(char* name, outFileData* data);
int          openConfigFile(outFileData* data, bool preopen);
void         closeFile(outFileData* data);
//
int          isVarInConfig(int var, t_reserveVar varList);
int          removeEndl(char* value);

ssize_t      findVarLen(const char* s);

int          isTokens(int c);

int          printConfigFiles(t_node* head);

#endif