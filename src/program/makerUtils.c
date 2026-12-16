#include "MakerUtils.h"
#include "makerMakeFile.h"
#include "makerBash.h"
#include "makerCmake.h"
#include "testFlags.h"
#include <ctype.h>

const size_t bSize = 9999;

int superStrcmp(const char* s1, const char* s2, size_t n) {
  if(!s1 || !s2 || n == 0)
    return -1;
  while (*s1 && *s2 && tolower(*s1) == tolower(*s2) && --n) {
    s1++;
    s2++;
  }
  return tolower(*s1) - tolower(*s2);
}

//*
//*
bool testIsIgnore(const char* name, const char* list) {
  if (!list)
    return false;
  size_t start = 0;
  size_t end = 0;
  while (list[start]) {
    extractVar(list, start, &end, EXTRACTVAR_TOC);
    if (strncmp(list + start, name, end) == 0) {
      return true;
    }
    start += end + TOKENSIZE;
  }
  return false;
}


static t_outVar* makeOutVar(const char* name) {
  t_outVar* out = calloc(1, sizeof(*out));
  if (!out)
    return NULL;
  out->name = strdup(name);
  return out;
}

t_outVar* makeOutVarLast(const char* name, t_outVar** list) {
  if (!list || !name)
    return NULL;
  if (!(*list)) {
    *list = makeOutVar(name);
    if (!(*list)) {
      return NULL;
    }
    return *list;
  }
  t_outVar* tmp = *list;
  while (tmp && tmp->next) {
    tmp = tmp->next;
  }
  tmp->next = makeOutVar(name);
  return tmp->next;
}

void freeOutVar(t_outVar** list) {
  if (!list)
    return;
  t_outVar* tmp = *list;
  t_outVar* next = NULL;
  while (tmp) {
    next = tmp->next;
    free(tmp->name);
    free(tmp);
    tmp = next;
  }
  *list = NULL;
}

void printOutVar(t_outVar* head) {
  size_t i = 0;
  while (head) {
    printf("[%zu]%s\n", i++, head->name);
    head = head->next;
  }
}

# define NL '\n'
# define B_SIZE 101

# define BUFFER_SIZE 200

typedef struct s_info {
  char*  tmp;
  char*  tmp2;
  char   readtmp[BUFFER_SIZE + 1];
  int    rv;
  size_t  cut;
}  t_info;

static void* ft_sfree(void* ptr) {
  free(ptr);
  return NULL;
}

static char* ft_strjoin(char* sfree, char* s2) {
  size_t s1_i = strlen(sfree ? sfree : "");
  size_t s2_i = strlen(s2 ? s2 : "");
  char* new = calloc(s1_i + s2_i + 1, sizeof(char));

  if (!new) {
    sfree = ft_sfree(sfree);
    return (NULL);
  }
  while (s1_i + s2_i-- > s1_i)
    new[s1_i + s2_i] = s2[s2_i];
  while (s1_i--)
    new[s1_i] = sfree[s1_i];
  if (*new == 0)
    new = ft_sfree(new);
  return (ft_sfree(sfree), new);
}

static char* ft_tiny_split(char* s, size_t* cut) {
  char* new = NULL;
  size_t  i = 0;

  while (s[i])
    if (s[i++] == '\n')
      break ;
  new = calloc(i + 1, sizeof(char));
  if (!new)
    return (new = ft_sfree(new));
  *cut = i;
  while (i--)
    new[i] = s[i];
  return (new);
}

static char  ft_find_nl(char* s) {
  size_t  i = 0;

  while (s && s[i]) {
    if (s[i] == '\n')
      return ('\n');
    i++;
  }
  return ('0');
}

static char* safe_return(char**  book, t_info* t_val) {
  t_val->tmp = ft_tiny_split(*book, &t_val->cut);
  if (!t_val->tmp) {
    *book = ft_sfree(*book);
    return (NULL);
  }
  t_val->tmp2 = *book;
  *book = ft_strjoin(NULL, *book + t_val->cut);
  t_val->tmp2 = ft_sfree(t_val->tmp2);
  return (t_val->tmp);
}

char* get_next_line(int fd) {
  static char* book = NULL;
  t_info    t_val;

  if (fd < 0 || BUFFER_SIZE <= 0 || fd > 255)
    return (book = ft_sfree(book));
  if (!book)
    book = calloc(1, sizeof(char));
  if (!book)
    return (NULL);
  t_val.rv = 0;
  while (ft_find_nl(book) == '0') {
    r_bzero(t_val.readtmp, BUFFER_SIZE + 1);
    t_val.rv = read(fd, t_val.readtmp, BUFFER_SIZE);
    if (t_val.rv <= 0)
      break ;
    book = ft_strjoin(book, t_val.readtmp);
    if (!book)
      return (NULL);
  }
  if (t_val.rv == -1 || (t_val.rv <= 0 && *book == 0)) {
    book = ft_sfree(book);
    return (NULL);
  }
  return (safe_return(&book, &t_val));
}

inline short printNl(const int fd) {
  return write(fd, "\n", 1);
}

size_t output(int fd, const char * s, ...) {
  char buffer[bSize + 1];
  va_list list;
  va_start(list, s);
  const int len = vsnprintf(buffer, bSize, s, list);
  if (len > 0)
    put_str(buffer, fd, false);
  va_end(list);
  return len;
}


#include <time.h>

# define CSBHEADERLINE " - - - - - - - - - - - - - - - "

const char* targetName(int id) {
  if (id < NUMBER_OF_OS)
    return SYS_NAMES[id];
  if (id == k_t_web)
    return "WEB";
  return "- - -";
}

size_t scbHeader(outFileData* data, const char* comment, const char* uName, const char* pName, const char* fType) {
  time_t rawtime;
  struct tm* timeinfo;
  time(&rawtime);
  const char* maker = uName ? uName : "unknown";
  timeinfo = localtime(&rawtime);
  size_t out = 0;
  out += output(data->fd, "%s" CSBHEADERLINE "%s" CSBHEADERLINE "%s\n", comment, comment, comment);
  out += output(data->fd, "%s %s Make with scb on %s",comment, fType, asctime(timeinfo));
  out += output(data->fd, "%s from -> %s to -> %s\n", comment, SYS_NAMES[SYSTYPE], targetName(data->target));
  out += output(data->fd, "%s built by %s\n", comment, maker);
  out += output(data->fd, "%s project name -> %s\n", comment, pName);
  out += output(data->fd, "%s config file  -> %s\n", comment, data->configFile.name);
  out += output(data->fd, "%s" CSBHEADERLINE "%s" CSBHEADERLINE "%s\n", comment, comment, comment);
  out += output(data->fd, "\n\n");
  return out;
}

#include <ctype.h>

static int getTarget(t_SCB* scb) {
  const char* const os = fv_get_value(scb->mainData->flagValue, flags_target);
  for (int i = 0; SYS_NAMES[i]; i++) {
    if (superStrcmp(SYS_NAMES[i], os, strlen(SYS_NAMES[i]) + 1) == 0)
      return i;
  }
  if (superStrcmp(os, "web", 4) == 0) { return k_t_web; }
  return unknown;
}

outFileData makerSetup(t_SCB* in, int mode) {
  outFileData data;
  r_bzero(&data, sizeof(data));
  data.var.size = (sizeof(reservedVarNames) / sizeof(char*)) - 1;
  data.scb = in;
  data.outputType = mode;
  data.workingDirectory = in->path;
  if (read_byte(in->mainData->flags, flags_target)) {
    data.target = getTarget(in);
  }
  else
    data.target = SYSTYPE;
  return data;
}

# include "makerMakeFile.h"

//fprintf(stderr, "no config file found, do you want to continue?\n");
//fprintf(stderr, "[y] yes | [m] make one | anyting else no\n");
char* dialogBox(const char* question, const char* option, unsigned int responseSize) {
  fprintf(stderr, "%s\t\n", question);
  fprintf(stderr, "%s\t\n", option);
  if (responseSize == 0)
    return 0;
  static char out[1001];
  ssize_t l = read(STDIN_FILENO, out, responseSize); //! add safety
  out[l] = 0;
  return out;
}


size_t findDot(const char* s) {
  size_t i = 0;
  while (s[i]) {
    if (s[i] == ':')
      return i;
    i++;
  }
  return 0;
}

int printConfigFiles(t_node* head) {
  char buff[PATH_MAX + 1];
  memset(buff, '_', PATH_MAX);
  buff[PATH_MAX] = 0;
  t_node* tmp = head;
  size_t maxLen = 0;
  int nbConfigFile = 0;
  for (; tmp; tmp = tmp->next) {
    if (IS_SCB(tmp)) {
      nbConfigFile++;
      const size_t l = strlen(tmp->data.name);
      maxLen < l ? maxLen = l: maxLen;
    }
  }
  if (nbConfigFile) {
    tmp = head;
    int index = 0;
    printf("%.*s\n", (int)maxLen + 4, buff);
    for (; tmp; tmp = tmp->next) {
      if (tmp->data.type == configFile) {
        printf("[%i]%s\n", ++index,tmp->data.name);
      }
    }
    printf("%.*s\n", (int)maxLen + 4, buff);
  }
  return nbConfigFile;
}

static char* getConfigName(outFileData* data, unsigned int i) {
  if (!data || i == 0) return NULL;
  t_node* t = data->scb->node;
  unsigned int j = 0;
  while (t) {
    if (IS_SCB(t)) {
      j++;
      if (j == i) {
        return t->data.name;
      }
    }
    t = t->next;
  }
  return NULL;
}

bool newFile(char *name, outFileData *data) {
  if (!name || !data)
    return false;
  data->fd = open(name, O_CREAT | O_TRUNC | O_RDWR, 0644);
  if (!data->fd)
    return false;
  return true;
}

static const char* const defaultFile[] = {
  "#start",
  "NAMEX:",
  "",
  0x0
};

static const char* const crossplatform[] = {
  "",
  "# comp rules",
  "LINUX_COMP:",
  "  %_T_LINUX\\ \\ cc",
  "  %_T_WINDOWS\\ add c c/c++ comp",
  "  %_T_MACOS\\ \\ add c c/c++ comp",
  "",
  "WINDOWS_COMP:",
  "  %_T_LINUX\\ \\ add c c/c++ comp",
  "  %_T_WINDOWS\\ cl",
  "  %_T_MACOS\\ \\ add c c/c++ comp",
  "",
  "MACOS_COMP:",
  "  %_T_LINUX\\ \\ add c c/c++ comp",
  "  %_T_WINDOWS\\ add c c/c++ comp",
  "  %_T_MACOS\\ \\ cc",
  "",
  "CC:",
  "  %_P_LINUX\\ \\ %LINUX_COMP",
  "  %_P_MACOS\\ \\ %MACOS_COMP",
  "  %_P_WINDOWS\\ %WINDOWS_COMP",
  "  %_LOG",
  "",
  "CXX:",
  "  %_P_LINUX\\ \\ %LINUX_COMP",
  "  %_P_MACOS\\ \\ %MACOS_COMP",
  "  %_P_WINDOWS\\ %WINDOWS_COMP",
  "",
  "CFLAGS:   add c   flag",
  "CXXFLAGS: add c++ flag",
  "",
  "dev:",
  "  devflags",
  "\n\n\n",
  "# buid program",
  "#PROG: add flags or lib",
  "# buid lib (.a file)",
  "#LIB:  add flags or lib",
  "# buid lib (.so file)",
  "#DLIB: add flags or lib",
  0x0
};

typedef enum : int {
  cf_simple,
  cf_crossplatform,
  cf_invalid,
} configFileFab;

static bool makeDefaultConfigFile(outFileData* data, configFileFab fab) {
  if (fab < 0 || fab >= cf_invalid) {
    fprintf(stderr, "invalid choice\n");
    return false;
  }
  const int fd = open("ConfigFile.scb", O_CREAT | O_TRUNC | O_RDWR, 0644);
  if (fd <= 0) {
    fprintf(stderr, "scb: failed to create default config file %s\n", strerror(errno));
    return false;
  }
  //! add safety later
  const char* name = strrchr(data->scb->path, FILE_SEP) + 1;
  output(fd, "NAME:%s\n", name);
  const char* const* print = 0x0;
  switch ((int)fab) {
  case cf_simple:
    print = defaultFile;
    break ;
  case cf_crossplatform:
    print = crossplatform;
    break ;
  }
  for (size_t i = 0; print[i]; i++) {
    output(fd, "%s\n", print[i]);
  }
  output(fd, "#\n");
  close(fd);
  printf("config file generated\n");
  return true;
}

static int makeChoiseNoConfigFile(char response, outFileData* data) {
  if (response == 'c') {
    return 0;
  }
  else if (response == 'g') {
    fprintf(stdout, "0: default\n1:cross platform\n");
    const char* res = dialogBox("what type of file?", "[number]", 2);
    const int n = atoi(res);
    makeDefaultConfigFile(data, n);
    return 1;
  }
  return 1;
}

const char* findCommentFromType(int type) {
  if (type >= 0) {
    return strchr(buildFileLanguage[type], ':') + 1;
  }
  return "";
}

static int readConfigFile(t_configValue* file) {
  size_t alloc = 40;
  size_t index = 0;
  char* l = "";
  file->rawData = calloc(alloc, sizeof(char*));
  while (l) {
    if (alloc / 2 == index) {
      alloc *= 2;
      file->rawData = realloc(file->rawData, sizeof(char*) * alloc);
    }
    file->rawData[index] = get_next_line(file->fd);
    l = file->rawData[index];
    index++;
  }
  return 0;
}


int openConfigFile(outFileData* data, bool preopen) {
  if (!data->configFile.name) {
    return 1;
  }
  const char* const root = av_read(&data->scb->mainData->avNoFlags, 0);
  char  path[MAXPATHLEN + 1];
  snprintf(path, MAXPATHLEN + 1, "%s/%s", root, data->configFile.name);
  const char* name  = preopen ? data->configFile.name : path;
  data->configFile.fd = open(name, O_RDONLY);
  if (data->configFile.fd <= 0) {
    perror(name);
    return 1;
  }
  fprintf(stderr, "config file path -> %s/%s\n", root, data->configFile.name);
  return readConfigFile(&data->configFile);
}

static int closeConfigFile(outFileData* data) {
  if (data->configFile.fd) {
    close(data->configFile.fd);
    size_t i = 0;
    while (data->configFile.rawData[i]) {
      free(data->configFile.rawData[i]);
      i++;
    }
    free(data->configFile.rawData);
    data->configFile.rawData = NULL;
    return 0;
  }
  return 1;
}

void printVar(outFileData* data) {
  for (size_t i = 0; i < data->var.size; i++) {
    printf("%s[%c]\n", reservedVarNames[i], data->var.varValue[i] ? 'x' : ' ');
  }
}

int removeEndlP(char* value, size_t p) {
  if (!value || p < 1)
    return 0;
  if (value[p - 1] == '\n') {
    value[p - 1] = 0;
    return 1;
  }
  return 0;
}

int removeEndl(char* value) {
  if (!value)
    return 0;
  ssize_t l = strlen(value);
  for (; l >= 0; l--) {
    if (value[l] == '\n') {
      value[l] = 0;
      return 1;
    }
  }
  return 0;
}

void extractVar(const char* l, size_t start, size_t *end, char const sep) {
  size_t i = 0;
  while (l[start + i]) {
    if (l[start + i] == sep) {
      // need to see if i can fix bug with \sep
      break ;
    }
    i++;
  }
  *end = i;
}

static int isVarName(const char* const str, const char* const* var) {
  int i = 0;
  for (; var[i]; i++) {}
  const int size = i;
  for (i = 0; i < size; i++) {
    size_t varLen = strlen(var[i]);
    if (strncmp(str, var[i], varLen) == 0 && str[varLen] == ':') {
      return i;
    }
  }
  return -1;
}

int checkVar(outFileData* data) {
  if (data->configFile.fd <= 0)
    return 0;
  for (size_t i = 0; data->configFile.rawData[i]; i++) {
    const int res = isVarName(data->configFile.rawData[i], reservedVarNames);
    if (res >= 0 && !data->var.varValue[res]) {
      data->var.varValue[res] = true;
    }
    else if (res >= 0) {
      fprintf(stderr, "scb: %s tried to redeclared at ->\n", reservedVarNames[res]);
      fprintf(stderr, "%s:%zu\n",data->configFile.name, i + 1);
      return 2;
    }
    const bool* array = data->var.varValue;
    if (array[Vprog] + array[Vlib]  + array[Vdlib] > 1) {
      fprintf(stderr, MULT_COMPILE_RULES);
      return 3;
    }
  }
  return 0;
}

static bool isVar(const char* line, const char* varName, size_t l) {
  return (strncmp(line, varName, l) == 0 && line[l] == ':');
}

ssize_t addTo(char* to, const char* line, ssize_t* curentLen) {
  const size_t len = strlen(line);
  if (MAX_VAR_NAME_LEN - (int)(*curentLen) + (int)len < 0) {
    fprintf(stderr, "scb: var name is too long\n");
    return 0;
  }
  memcpy(to + *curentLen, line, len + 1);
  *curentLen += len;
  return len;
}

ssize_t addToc(char* to, char c, size_t curentLen) {
  if (MAX_VAR_NAME_LEN - (int)curentLen < 0) {
    fprintf(stderr, "scb: var is too long\n");
    to[curentLen] = 0;
    return 0;
  }
  to[curentLen] = c;
  return 1;
}

size_t skipWhiteSpace(const char* s, size_t start) {
  size_t i = 0;
  if (!s || *s == '\n')
    return 0;
  while (isspace(s[i + start])) {
    i++;
  }
  return i;
}

inline int isTokens(int c) {
  unsigned short i = 0;
  while (TOKENS_LIST[i]) {
    if (TOKENS_LIST[i] == c)
      return c;
    i++;
  }
  return 0;
}

ssize_t findVarLen(const char* s) {
  ssize_t i = 0;
  while ((s[i] && \
    !isspace(s[i]) && \
    isalnum(s[i]) && \
    !isTokens(s[i])) \
    || s[i] == '_')
  { i++; }
  return i;
}

static void getParsingError(int type) {
  if (type < 0)
    type *= -1;
  const char* line = "";
  if (type == L_invalid || type == L_unknown) {
    line = "line is invalid";
  }
  else if (type == L_var) { line = "invalid declaration";}
  else if (type == L_varValue) { line = "floting value"; }
  else if (type == L_varDef)   { line = "invalide global declaration"; }
  fprintf(stderr,"%s\n", line);
}

static inline bool valid(int prev, int now) {
  if (now == L_invalid || now == L_unknown)
    return false;
  if (now == L_varValue) {
    if (prev == L_var || prev == L_varValue || prev == L_varDef) {
      return true;
    }
    return false;
  }
  return now >= 0 ? true : false;
}


static int testCVar(const char* s) {
  int i = 0;
  const size_t varlen = findVarLen(s + 1);
  for (; reservedVarNames[i]; i++) {
    const size_t scbVar = findVarLen(reservedVarNames[i]);
    // can't match if too long
    if (varlen > scbVar) { continue ; }
    if (strncmp(s + 1, reservedVarNames[i], scbVar) == 0) {
      return i + 1;
    }
  }
  return 0;
}

static int isLineValid(const char* s) {
  int lineType = s ? L_unknown : L_empty;
  if (s) {
    if (*s == '#' || *s == '\n') {
      return *s == '#' ? L_comment : L_empty;
    }
    else if (isdigit(*s) || *s == ':' ) { return L_invalid; }
    else if (isspace(*s))  { lineType = L_varValue; }
    else if (isalpha(*s))  { lineType = L_var; }
    else if (*s == '+' && isalpha(*(s + 1))) {
      const int find = testCVar(s);
      if (find) {
        fprintf(stderr, "scb: try to redefine %s\n", reservedVarNames[find - 1]);
        return L_invalid;
      }
      s++; // skip '+'
      lineType = L_varDef;
    }
    else if (!isalpha(*s)) { return  L_invalid; }
    size_t i = 0;
    while (s[i]) {
      if ((!isspace(s[i]) && lineType == L_varValue) || \
      (s[i] == ':' && lineType == L_var)) { return lineType; }
      //
      if (s[i] == ':' && lineType == L_varDef) { return lineType; }
      if (isspace(s[i]) && (lineType == L_var || lineType == L_varDef))
        break ;
      i++;
    }
    lineType *= -1; //! flip value to show error
  }
  return lineType;
}


int checkIfFileValid(outFileData* data) {
  if (data->configFile.fd <= 0) {
    //todo remove
    fprintf(stderr, "no configfile\n");
    return 0;
  }
  size_t i = 0;
  int prev = L_empty;
  while (data->configFile.rawData[i]) {
    const char* l = data->configFile.rawData[i];
    const int line = isLineValid(l);
    if (!valid(prev, line)) {
      const char endl = NEWLINE(l[strlen(l) - 1]) ? ':' : '\n';
      fprintf(stderr, "scb: invalid config file\n" \
        "%s:%zu - > %s%c", data->configFile.name, i + 1, l, endl);
      getParsingError(line);
      return FLIPERROR(line);
    }
    i++;
    prev = line;
  }
  return 0;
}

static size_t getEnvNameLen(const char* s) {
  size_t i = 0;
  while (s[i]) {
    if (isspace(s[i]) || isTokens(s[i])) {
      break ;
    }
    i++;
  }
  return i;
}

static void readEnv(outFileData* data, const char* s, ssize_t* total) {
  size_t i = 0;
  if (!data->scb->mainData->env)
    return ;
  const char* const* env = data->scb->mainData->env;
  s += 4;
  const size_t varLen = getEnvNameLen(s);
  while (env[i]) {
    if (strncmp(env[i], s, varLen) == 0 && env[i][varLen] == '=') {
      addTo(data->configFile.buffer, env[i] + varLen + TOKENSIZE, total);
      break ;
    }
    i++;
  }
}


static size_t findKeywordLen(const char* const s) {
  size_t i = 0;
  while (s[i]) {
    if (isTokens(s[i])) { break ; }
    if (isspace(s[i]))  { break ; }
    i++;
  }
  return i;
}


static short isValidKeyword(const char* s) {
  const size_t keyword = findKeywordLen(s);
  for (short i = 0; keyWords[i]; i++) {
    const size_t keywordTest = strlen(keyWords[i]);
    if (i != k_env && i != k_var) {
      if (keyword > keywordTest) { continue; }
    }
    if (strncmp(s, keyWords[i], keywordTest) == 0) {
      if (i == k_env || i == k_var) { return i; }
      else {
        return (
          (isspace(s[keywordTest]) || isTokens(s[keywordTest]) || !s[keyword]) ? i : -1);
      }
    }
  }
  return -1;
}

static bool testPlatform(const int platform) {
  return !(platform == SYSTYPE);
}



static int testKeyWord(outFileData* data, const char* s, size_t* dis, ssize_t* total) {
  const size_t len = findVarLen(s);
  *dis += len + (TOKENSIZE * 2);
  const short i = isValidKeyword(s);
  if (i == -1) {
    fprintf(stderr, "scb: %.*s invalid keyword\n", (int)len, s);
    return 1;
  }
  // test system target
  if (i < NUMBER_OF_OS) { return testPlatform(i); }
  else if (i < NUMBER_OF_OS * 2) {
    return (!((data->target + NUMBER_OF_OS) == i));
  }
  else if (i == k_env) {
    readEnv(data, s, total);
    return 0;
  }
  else if (i == k_shell) {
    if (!data->shellFt) { return 1; }
    data->shellFt(data, total);
    return 0;
  } else if (i == k_shell_end) {
    if (!data->shellEndFt) { return 1; }
    data->shellEndFt(data, total);
    return 0;
  } else if (i == k_var) {
    if (!data->summonVarFt) { return 1; }
    *dis += data->summonVarFt(data, total, s + len);
    return 0;
  } else if (i == k_root) {
    const char* path = av_read(&data->scb->mainData->avNoFlags, 0);
    addTo(data->configFile.buffer, path, total);
    addToc(data->configFile.buffer, FILE_SEP, (*total));
    (*total)++;
  }
  else if (i == k_log) {
    fprintf(stderr, "[%3.zu]info:%s|\n", *total, data->configFile.buffer);
  }
  else if (i == k_dev) {
    const bool isDevMode = read_byte(data->scb->mainData->flags, flags_dev);
    return !isDevMode; //read rest of line if dev mode
  }
  else if (i == k_t_web ) { return !(data->target == k_t_web); }
  else if (i == k_t_target) {
    char b[50];
    snprintf(b, 50, "--target=%s", targetName(data->target));
    addTo(data->configFile.buffer, b, total);
    return 0;
  }
  return 0;
}

static bool IsKnowVar(outFileData* data, ssize_t* total, const size_t varlen, const char* name) {
  size_t i = 0;
  while (reservedVarNames[i]) {
    if (strncmp(name, reservedVarNames[i], varlen) == 0) {
      if (isVarInConfig(i, data->var)) {
        return false;
      }
      else {
        addTo(data->configFile.buffer, reserveVarNameDefaultValue[i], total);
        return true;
      }
    }
    i++;
  }
  return false;
}

static ssize_t tokensInterpretor(char t, outFileData* data, ssize_t* total, size_t i) {
  char toAdd = ' ';
  const bool colorMode = read_byte(data->scb->mainData->flags, flags_color);
  const char* const warning = colorMode ? YEL "warning" WHT : "warning";
  switch (t) {
    case '\\':
    case '%':
    case ';':
    case '!':
      toAdd = t;
      break ;
    case 'n':
      toAdd = '\n';
      break ;
    case ' ':
      return 0;
    break ;
    default:
      fprintf(stderr, "%s: line %zu unknown token ascii[%d]\\%c replace by space\n", warning, ++i , t, t);
  }
  return addToc(data->configFile.buffer, toAdd, (*total)++);
}

# define MAX_RECRSIVE_DEP 2000
static int recursiveDep = 0;

size_t getValue(outFileData* data, ssize_t* total, const size_t start, const char* name) {
  if ((int)(*total) > MAX_VAR_NAME_LEN || recursiveDep == MAX_RECRSIVE_DEP)
    return 0;
  recursiveDep++;
  size_t i = 0;
  const char* line = NULL;
  size_t nameLen = name ? findVarLen(name) : 0;
  if (name  == NULL) {
    i = start;
    line = data->configFile.rawData[i];
    nameLen = findVarLen(line + 1) + 1;
    goto START_LOOKING;
  }
  if (IsKnowVar(data, total, nameLen, name))
    return nameLen;
  while (data->configFile.rawData[i]) {
    line = data->configFile.rawData[i];
    if (i > start) { return nameLen; }
    if (strncmp(line, name, nameLen) == 0 && line[nameLen] == ':') { break ; }
    i++;
    if (!data->configFile.rawData[i]) { return nameLen; }
  }
  START_LOOKING: ;
  size_t j = nameLen + 1;
  bool nlValid = false;
  do {
    const size_t lineLen = strlen(line);
    nlValid = false;
    while (j < lineLen) {
      if (line[j] == '%') {
        if (line[j + 1] == '_') {
          if (testKeyWord(data, line + j + (TOKENSIZE * 2), &j, total)) { break ; }
          else { continue ; }
        }
        j += getValue(data, total, i, line + j + TOKENSIZE) + TOKENSIZE;
        continue ;
      }
      if (line[j] == '\\') {
        tokensInterpretor(line[j + 1], data, total, i);
        j += 2;
        continue ;
      }
      addToc(data->configFile.buffer, line[j], (*total));
      (*total)++;
      j++;
    }
    (*total) -= removeEndl(data->configFile.buffer);
    line = data->configFile.rawData[i] ? data->configFile.rawData[i + 1] : NULL;
    i++;
    if (isLineValid(line) == L_varValue) {
      j = skipWhiteSpace(line, 0);
      nlValid = true;
    }
  } while (nlValid);
  return nameLen;
}


//* return value from file or default value
const char* readVariableName(outFileData* data, e_reservedVarNames name) {
  r_bzero(data->configFile.buffer, MAX_VAR_NAME_LEN);
  size_t i = 0;
  ssize_t curentLen = 0;
  const size_t len = strlen(reservedVarNames[name]);
  recursiveDep = 0;
  if (isVarInConfig(name, data->var)) {
    while (data->configFile.rawData[i]) {
      if (isVar(data->configFile.rawData[i], reservedVarNames[name], len)) {
        getValue(data, &curentLen, i, reservedVarNames[name]);
        break ;
      }
      i++;
    }
  }
  else {
    //! undefined behavior if you call a: abc %CC
    //! wonder if a = "" if cc not set
    //* safe because default value don't have token
    const size_t valueLen = strlen(reserveVarNameDefaultValue[name]) + 1;
    memcpy(data->configFile.buffer, reserveVarNameDefaultValue[name], valueLen);
  }
  return data->configFile.buffer;
}


inline int isVarInConfig(int var, t_reserveVar varList) {
  if (var > (int)varList.size)
    return false;
  return varList.varValue[var];
}

int makerStart(outFileData* data) {
  int error = 0;
  if (data->isOpen) { return 0; }
  const int nbConfigFile = printConfigFiles(data->scb->node);
  if (!nbConfigFile) {
  const char* r =  \
  dialogBox(NO_CONFIG_FILE, CONFIG_FILE_QUESTION, 2);
    if (makeChoiseNoConfigFile(r[0], data)) {
      fprintf(stderr, "scb: stop\n");
      return 1;
    } else { return 0; } // continue case
  } else if (nbConfigFile == 1) {
    printf("config file found\n");
    data->configFile.name = getConfigName(data, 1);
  }
  else {
    const char* r = dialogBox(WITCH_FILE, "[number]", 2);
    const int n = atoi(r);
    if (n == 0 || n > nbConfigFile) {
      error += 1;
      const int rLen = strlen(r); //rm nl at the end
      fprintf(stderr, "scb: %.*s invalid value\n", rLen - 1, r);
    }
    data->configFile.name = getConfigName(data, n);
  }
  error += openConfigFile(data, false);
  return error;
}

int runOutFile(outFileData* data) {
  ssize_t outB = 0;
  int error = 0;
  // look if preopen
  if (!data->isOpen) {
    error += checkIfFileValid(data);
    error += checkVar(data);
  }
  //! printVar(data); !add flag for showing it
  if (error) {
    fprintf(stderr, ERROR_FILE, error);
    return error;
  }
  if (data->outputType == makefile)   { outB = buildMakefile(data); }
  else if (data->outputType == sh)    { outB = buildBash(data); }
  else if (data->outputType == cmake) { outB = buildCmake(data); }
  closeConfigFile(data);
  printf("total byte prints > %zu\n", outB);
  return error;
}
