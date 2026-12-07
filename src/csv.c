/* csv.c - Generic libcsv binding for Agena.
 * Created by Gemini AI, November 30, 2026
 */

/*

watch()
fd := io.open('../data/viking2.csv');
L := csv.parse(fd);
io.close(fd)
watch():

watch()
K := utils.readcsv('c:/agena/data/viking2.csv');
watch():

#K := totable(K);
#map(<: x -> totable(x) :>, K, inplace=true);

L == K:

for i to size L do
   if L[i] <> K[i] then print(i, L[i], K[i]) fi
od

*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>

#include <csv.h>

#define csv_c
#define LUA_LIB

#include "agena.h"
#include "agnxlib.h"

#define CSV_READ_BUFSIZE 65536

#ifndef AGN_MAXFIELDS
#define AGN_MAXFIELDS 1024
#endif


typedef struct {
  lua_State *L;
  int rows_tbl;          /* stack index of outer result table */
  int row_tbl;           /* stack index of current row table */
  lua_Integer row_idx;   /* 1-based output row index */
  lua_Integer col_idx;   /* 1-based current CSV column in row */
  lua_Integer out_col;   /* 1-based output column index */
  /* Options */
  int convert;           /* attempt strtod numeric conversion */
  int comma;             /* allow decimal comma -> decimal dot */
  int ignorespaces;      /* strip ASCII spaces ' ' inside fields */
  int skipfaultylines;   /* incomplete lines will be ignored */
  int flat;              /* unpack multi-field rows into outer table */
  int newseq;            /* wrap single-field rows into a 1-element table */
  int max_rows;          /* >0 to stop after N rows (e.g., 1 for header) */
  int iterate;           /* 1 = return a single row sequence per call */
  /* Optional column projection (1-based indices) */
  int *fields;           /* size AGN_MAXFIELDS: 0 = skip, >0 = target slot */
  int nfields;           /* number of requested columns */
  int maxfields;         /* highest column index requested */
  int faulty_tbl;        /* stack index of faultylines table, or 0 */
  /* State & error handling */
  int stop_requested;    /* set to 1 when max_rows or error is reached */
  char err_msg[128];     /* deferred error message so C buffers always free */
  char *scratch;         /* reusable buffer for comma/ignorespaces cleanup */
  size_t scratch_cap;
  lua_Integer csv_line;  /* 1-based physical CSV line counter */
  lua_Integer expected_cols;
} csv_ctx_t;

typedef struct {
  FILE *fp;
  struct csv_parser p;
  csv_ctx_t ctx;
  int initialized;
  int finished;
} csv_iter_t;


static FILE *check_file (lua_State *L, int idx) {
  FILE **pf = (FILE **)luaL_checkudata(L, idx, LUA_FILEHANDLE);
  if (*pf == NULL)
    luaL_error(L, "attempt to use a closed file");
  return *pf;
}

static char *get_scratch (csv_ctx_t *ctx, size_t need) {
  if (need > ctx->scratch_cap) {
    size_t new_cap = (need < 256) ? 256 : need * 2;
    char *p = (char *)realloc(ctx->scratch, new_cap);
    if (!p) {
      strcpy(ctx->err_msg, "out of memory in csv parser");
      ctx->stop_requested = 1;
      return NULL;
    }
    ctx->scratch = p;
    ctx->scratch_cap = new_cap;
  }
  return ctx->scratch;
}

static void push_processed_field (csv_ctx_t *ctx, const char *s, size_t len) {
  lua_State *L = ctx->L;
  const char *src = s;
  size_t slen = len;
  size_t i;
  if (ctx->ignorespaces && slen > 0) {
    char *buf = get_scratch(ctx, slen + 1);
    size_t j = 0;
    if (!buf) return;
    for (i = 0; i < slen; i++) {
      if (src[i] != ' ') buf[j++] = src[i];
    }
    buf[j] = '\0';
    src = buf;
    slen = j;
  }
  if (ctx->convert && slen > 0) {
    char *buf = get_scratch(ctx, slen + 1);
    char *endptr = NULL;
    int has_comma = 0;
    double val;
    if (!buf) return;
    if (src != buf) memcpy(buf, src, slen);
    buf[slen] = '\0';
    if (ctx->comma) {
      for (i = 0; i < slen; i++) {
        if (buf[i] == ',') { buf[i] = '.'; has_comma = 1; }
      }
    }
    errno = 0;
    val = strtod(buf, &endptr);
    if (errno == 0 && endptr == buf + slen) {
      lua_pushnumber(L, (lua_Number)val);
      return;
    }
    if (has_comma) {
      lua_pushlstring(L, s, len);
      return;
    }
  }
  lua_pushlstring(L, src, slen);
  if (ctx->convert && slen > 0)
    /* try to convert to complex number, replaces string with complex number, otherwise leaves string on stack, 7.13.5 */
    agnL_strtocomplex (L, -1);
  return;
}


static void cb_field (void *field, size_t len, void *data) {
  csv_ctx_t *ctx = (csv_ctx_t *)data;
  lua_State *L = ctx->L;
  const char *s = (const char *)field;
  if (ctx->stop_requested) return;
  ctx->col_idx++;
  if (ctx->row_tbl == 0) {
    if (ctx->fields != NULL) {
      int j;
      agn_createseq(L, ctx->nfields);
      ctx->row_tbl = lua_gettop(L);
      for (j = 1; j <= ctx->nfields; j++) {
        lua_pushboolean(L, 0);
        lua_seqrawseti(L, ctx->row_tbl, j);
      }
    } else {
      agn_createseq(L, 0);
      ctx->row_tbl = lua_gettop(L);
    }
  }
  if (ctx->fields != NULL) {
    int out_pos;
    if (ctx->col_idx > AGN_MAXFIELDS) return;
    out_pos = ctx->fields[ctx->col_idx - 1];
    if (out_pos == 0) return;
    push_processed_field(ctx, s, len);
    if (ctx->stop_requested) return;
    lua_seqrawseti(L, ctx->row_tbl, out_pos);
    ctx->out_col++;
  } else {
    /* NEU: Wenn Zeile 1 die Spaltenzahl (nfields) festgelegt hat, überschüssige Spalten ignorieren */
    if (ctx->nfields > 0 && ctx->col_idx > ctx->nfields) return;
    ctx->out_col++;
    push_processed_field(ctx, s, len);
    if (ctx->stop_requested) return;
    lua_seqrawseti(L, ctx->row_tbl, (int)ctx->out_col);
  }
}


static void cb_row (int c, void *data) {
  csv_ctx_t *ctx = (csv_ctx_t *)data;
  lua_State *L = ctx->L;
  int is_empty;
  lua_Integer nfields, i;
  (void)c;
  if (ctx->stop_requested) return;
  ctx->csv_line++;
  is_empty = (ctx->col_idx == 0) ||
             (ctx->col_idx == 1 && lua_objlen(L, ctx->row_tbl) == 0);
  if (is_empty) {
    if (ctx->row_tbl != 0) {
      lua_settop(L, ctx->row_tbl - 1);
      ctx->row_tbl = 0;
    }
    ctx->col_idx = 0;
    ctx->out_col = 0;
    return;
  }
  if (ctx->fields == NULL && ctx->nfields == 0) {
    ctx->nfields = (int)ctx->out_col;
  }
  if (ctx->expected_cols == 0) {
    ctx->expected_cols = ctx->col_idx;
  }
  {
    lua_Integer req = (ctx->fields != NULL && ctx->maxfields > ctx->expected_cols)
                      ? ctx->maxfields : ctx->expected_cols;
    if (ctx->col_idx < req) {
      if (ctx->skipfaultylines) {
        if (ctx->row_tbl != 0) {
          lua_settop(L, ctx->row_tbl - 1);
          ctx->row_tbl = 0;
        }
        ctx->col_idx = 0;
        ctx->out_col = 0;
        return;
      } else {
        sprintf(ctx->err_msg, "expected at least %d fields, got %d, at CSV line %ld",
                (int)req, (int)ctx->col_idx, (long)ctx->csv_line);
        ctx->stop_requested = 1;
        return;
      }
    }
  }
  if (ctx->iterate) {
    ctx->row_tbl = 0;
    ctx->col_idx = 0;
    ctx->out_col = 0;
    ctx->stop_requested = 1;
    return;
  }
  nfields = (ctx->fields != NULL) ? ctx->nfields : ctx->out_col;
  if (nfields > 1) {
    if (ctx->flat) {
      for (i = 1; i <= nfields; i++) {
        lua_seqrawgeti(L, ctx->row_tbl, (int)i);
        ctx->row_idx++;
        lua_seqrawseti(L, ctx->rows_tbl, (int)ctx->row_idx);
      }
      lua_pop(L, 1);
    } else {
      ctx->row_idx++;
      lua_seqrawseti(L, ctx->rows_tbl, (int)ctx->row_idx);
    }
  } else {
    if (ctx->newseq) {
      ctx->row_idx++;
      lua_seqrawseti(L, ctx->rows_tbl, (int)ctx->row_idx);
    } else {
      lua_seqrawgeti(L, ctx->row_tbl, 1);
      ctx->row_idx++;
      lua_seqrawseti(L, ctx->rows_tbl, (int)ctx->row_idx);
      lua_pop(L, 1);
    }
  }
  ctx->row_tbl = 0;
  ctx->col_idx = 0;
  ctx->out_col = 0;
  if (ctx->max_rows > 0 && ctx->row_idx >= ctx->max_rows)
    ctx->stop_requested = 1;
}


/* Parse native Agena `option = value` pairs from stack index `pos` up to `*nargs` */
static void aux_checkcsvoptions (lua_State *L, int pos, int *nargs, csv_ctx_t *ctx,
                                unsigned char *delim, unsigned char *quote,
                                const char *procname) {
  int maxopts = 12;  /* max number of supported options */
  while (maxopts-- && *nargs >= pos && lua_ispair(L, *nargs)) {
    agn_pairgetiall(L, *nargs);  /* pushes key at -2, value at -1 */
    if (!agn_isstring(L, -2)) {
      agn_poptoptwo(L);
      luaL_error(L, "Error in " LUA_QS ": string option name expected.", procname);
    }
    {
      const char *opt = agn_tostring(L, -2);
      /* #1 delim */
      if (tools_streq(opt, "delim")) {
        if (!agn_isstring(L, -1) || lua_objlen(L, -1) == 0) {
          agn_poptoptwo(L);
          luaL_error(L, "Error in " LUA_QS ": non-empty string expected for " LUA_QS ".", procname, opt);
        }
        *delim = (unsigned char)(agn_tostring(L, -1)[0]);
      } else if (tools_streq(opt, "quote")) {
      /* #2 quote */
        if (agn_isstring(L, -1)) {
          *quote = (lua_objlen(L, -1) > 0) ? (unsigned char)(agn_tostring(L, -1)[0]) : 0;
        } else if (lua_isboolean(L, -1) && !lua_toboolean(L, -1)) {
          *quote = 0;
        } else {
          agn_poptoptwo(L);
          luaL_error(L, "Error in " LUA_QS ": string or false expected for " LUA_QS ".", procname, opt);
        }

      } else if (tools_streq(opt, "fields")) {
      /* #3 fields */
        size_t sz, i;
        if (!lua_istable(L, -1) && !lua_isseq(L, -1)) {
          agn_poptoptwo(L);
          luaL_error(L, "Error in " LUA_QS ": table or sequence expected for " LUA_QS ".", procname, opt);
        }
        sz = agn_nops(L, -1);
        if (sz == 0) {
          agn_poptoptwo(L);
          luaL_error(L, "Error in " LUA_QS ": non-empty structure expected for " LUA_QS ".", procname, opt);
        }
        ctx->fields = (int *)agn_malloc(L, AGN_MAXFIELDS * sizeof(int), procname, NULL);
        memset(ctx->fields, 0, AGN_MAXFIELDS * sizeof(int));
        ctx->nfields = (int)sz;
        for (i=1; i <= sz; i++) {
          int col = (lua_istable(L, -1)) ?
             (int)agn_getinumber(L, -1, (int)i) :
             (int)lua_seqrawgetinumber(L, -1, (int)i);
          if (col < 1 || col > AGN_MAXFIELDS) {
            agn_poptoptwo(L);
            xfree(ctx->fields);
            luaL_error(L, "Error in " LUA_QS ": field %d is out-of-range.", procname, col);
          }
          ctx->fields[col - 1] = (int)i;
          if (col > ctx->maxfields) ctx->maxfields = col;
        }
      } else if (tools_streq(opt, "field")) {
      /* #4 field */
        if (!agn_isinteger(L, -1)) {
          agn_poptoptwo(L);
          luaL_error(L, "Error in " LUA_QS ": integer expected for " LUA_QS ".", procname, opt);
        }
        int col = (int)agn_tointeger(L, -1);
        if (col < 1 || col > AGN_MAXFIELDS) {
          agn_poptoptwo(L);
          luaL_error(L, "Error in " LUA_QS ": field %d is out-of-range.", procname, col);
        }
        ctx->fields = (int *)agn_malloc(L, AGN_MAXFIELDS * sizeof(int), procname, NULL);
        memset(ctx->fields, 0, AGN_MAXFIELDS * sizeof(int));
        ctx->nfields = 1;
        ctx->fields[col - 1] = 1;
        if (col > ctx->maxfields) ctx->maxfields = col;
      } else if (tools_streq(opt, "convert")) {
      /* #5 convert */
        ctx->convert = lua_toboolean(L, -1);
      } else if (tools_streq(opt, "comma")) {
      /* #6 comma */
        ctx->comma = lua_toboolean(L, -1);
      } else if (tools_streq(opt, "ignorespaces")) {
      /* #7 ignorespaces */
        ctx->ignorespaces = lua_toboolean(L, -1);
      } else if (tools_streq(opt, "flat")) {
      /* #8 flat */
        ctx->flat = lua_toboolean(L, -1);
      } else if (tools_streq(opt, "newseq")) {
      /* #9 newseq */
        ctx->newseq = lua_toboolean(L, -1);
      } else if (tools_streq(opt, "maxrows")) {
      /* #10 maxrows */
        ctx->max_rows = (int)luaL_checkinteger(L, -1);
      } else if (tools_streqx(opt, "skipfaulty", "skipfaultylines", NULL)) {
      /* #11 skipfaulty */
        ctx->skipfaultylines = lua_toboolean(L, -1);
      } else if (tools_streq(opt, "iterate")) {
      /* #12 iterate */
        ctx->iterate = lua_toboolean(L, -1);
      } else {
        agn_poptoptwo(L);
        if (ctx->fields) { free(ctx->fields); ctx->fields = NULL; }
        luaL_error(L, "Error in " LUA_QS ": unknown option " LUA_QS ".", procname, opt);
      }
    }
    (*nargs)--;
    agn_poptoptwo(L);
  }
}


static int no_space (unsigned char c) { (void)c; return 0; }

static int l_csv_parse (lua_State *L) {
  int nargs = lua_gettop(L);
  FILE *fp = check_file(L, 1);
  struct csv_parser p;
  csv_ctx_t ctx;
  unsigned char delim = ';';
  unsigned char quote = '"';
  /* unsigned char opts_flags = CSV_STRICT | CSV_APPEND_NULL; */
  unsigned char opts_flags = CSV_APPEND_NULL;
  memset(&ctx, 0, sizeof(ctx));
  ctx.L = L;
  ctx.convert = 1;
  aux_checkcsvoptions(L, 2, &nargs, &ctx, &delim, &quote, "csv.parse");
  if (csv_init(&p, opts_flags) != 0) {
    if (ctx.fields) xfree(ctx.fields);
    return luaL_error(L, "failed to initialize libcsv");
  }
  csv_set_delim(&p, delim);
  csv_set_quote(&p, quote);
  if (!ctx.ignorespaces)
    csv_set_space_func(&p, no_space);
  agn_createseq(L, 0);
  ctx.rows_tbl = lua_gettop(L);
  if (ctx.max_rows > 0 || ctx.iterate) {
    int ch;
    while (!ctx.stop_requested && (ch = fgetc(fp)) != EOF) {
      unsigned char b = (unsigned char)ch;
      if (csv_parse(&p, &b, 1, cb_field, cb_row, &ctx) != 1 && !ctx.stop_requested) {
        strcpy(ctx.err_msg, csv_strerror(csv_error(&p)));
        ctx.stop_requested = 1;
      }
    }
  } else {
    char buf[CSV_READ_BUFSIZE];
    size_t nread;
    while (!ctx.stop_requested && (nread = fread(buf, 1, sizeof(buf), fp)) > 0) {
      if (csv_parse(&p, buf, nread, cb_field, cb_row, &ctx) != nread && !ctx.stop_requested) {
        strcpy(ctx.err_msg, csv_strerror(csv_error(&p)));
        ctx.stop_requested = 1;
      }
    }
  }
  if (!ctx.stop_requested)
    csv_fini(&p, cb_field, cb_row, &ctx);
  csv_free(&p);
  if (ctx.fields) xfree(ctx.fields);
  free(ctx.scratch);
  if (*ctx.err_msg != '\0')
    return luaL_error(L, "Error in `csv.parse`: %s", ctx.err_msg);
  if (ctx.iterate) {
    if (lua_gettop(L) > ctx.rows_tbl) {
      return 1;
    }
    lua_pushnil(L);
    return 1;
  }
  if (ctx.row_idx == 0) {
    lua_pushnil(L);
    return 1;
  }
  lua_pushvalue(L, ctx.rows_tbl);
  return 1;
}

/* Converts a single Agena table, sequence or register obj of values into one properly escaped CSV row string.

   By default, the fields are separated by a semicolon. You may pass another single-letter delimiter with the
   optional second argument delim.

   Also by default, the values to be written will not be enclosed in single or double quotes, be they numbers,
   strings, Booleans or null's. If you give an enclosing single-letter quote as the optional third argument,
   then strings, Booleans and null's will be enclosed by quote. */
static int l_csv_format (lua_State *L) {
  const char *delim = luaL_optstring(L, 2, ";");
  const char *qstr = luaL_optstring(L, 3, "");
  unsigned char q = (unsigned char)qstr[0];
  int n, i, t, istable, isseq;
  luaL_Buffer b;
  t = lua_type(L, 1);
  istable = t == LUA_TTABLE;
  isseq   = t == LUA_TSEQ;
  luaL_typecheck(L, istable || isseq || t == LUA_TREG, 1, "table, sequence or register expected", t);
  n = (int)lua_objlen(L, 1);
  luaL_buffinit(L, &b);
  for (i = 1; i <= n; i++) {
    size_t len = 0;
    const char *s = NULL;
    int isnum;
    if (istable)
      lua_rawgeti(L, 1, i);
    else if (isseq)
      lua_seqrawgeti(L, 1, i);
    else
      agn_regrawgeti(L, 1, i);
    isnum = agn_isnumber(L, -1);
    if (lua_isnil(L, -1)) {
      s = "null"; len = 4;
    } else {
      s = lua_tolstring(L, -1, &len);
    }
    if (s != NULL) {
      if (i > 1) luaL_addstring(&b, delim);
      if (!isnum && q != '\0') {
        size_t out_cap = 2 * len + 3;
        char *out = agn_stralloc(L, out_cap, "csv.format", NULL);
        size_t written = csv_write2(out, out_cap, s, len, q);
        luaL_addlstring(&b, out, written);
        xfree(out);
      } else {
        luaL_addlstring(&b, s, len);
      }
    }
    lua_pop(L, 1);
  }
  luaL_pushresult(&b);
  return 1;
}


static const luaL_Reg csvlib[] = {
  {"parse",  l_csv_parse},
  {"format", l_csv_format},
  {NULL, NULL}
};

LUALIB_API int luaopen_csv (lua_State *L) {
  luaL_register(L, "csv", csvlib);
  return 1;
}
