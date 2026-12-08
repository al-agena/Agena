/*
** $Id: readstat.c, initiated November 04, 2026 $
** readstat binding for .sav SPSS Statistics Data Files
** See Copyright Notice in agena.h
** Created mostly by Gemini AI.
*/

/*
import readstat
L := readstat.read('../data/hotel.sav');
for i, j in L do print(i, j) od

readstat.save(L, 'hotelnew.sav');

L := readstat.read("C:/Program Files/PSPP-TESTING/share/pspp/examples/nhtsa.sav");
readstat.save(L, "nhtsa.new.sav");
K := readstat.read("nhtsa.new.sav");
L = K:
*/

#ifndef _WIN64
#ifndef _off64_t
#define _off64_t long long
#endif
#endif

#ifdef __OS2__
#define INCL_DOSMEMMGR
#include <os2.h>
#endif

#include <readstat.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>   /* for strcasecmp, strncasecmp */
#include <sys/types.h>
#include <unistd.h>   /* for access */

#define readstat_c
#define LUA_LIB

#include "agena.h"
#include "agenalib.h"
#include "agnxlib.h"
#include "prepdefs.h"  /* for __SOLARIS, IS32BIT */

#if 0
#if !(defined(__DJGPP__) || defined(__OS2__) || defined(LUA_ANSI))
#define AGENA_READSTATLIBNAME "readstat"
LUALIB_API int (luaopen_readstat) (lua_State *L);
#endif
#endif

/* Ensure ReadStat 1.1.9 success macro is defined */
#ifndef READSTAT_HANDLER_OK
#define READSTAT_HANDLER_OK 0
#endif

#ifndef READSTAT_HANDLER_ABORT
#define READSTAT_HANDLER_ABORT 1
#endif

/* Helper: Check if filename ends with .dta (case-insensitive) */
static int is_dta_file (const char *filename) {
  if (!filename) return 0;
  size_t len = strlen(filename);
  return (len >= 4 && strcasecmp(filename + len - 4, ".dta") == 0);
}

/* Helper to match file extension case-insensitively */
static int has_ext_ci (const char *filename, const char *ext) {
  size_t i;
  if (!filename || !ext) return 0;
  size_t flen = strlen(filename);
  size_t elen = strlen(ext);
  if (flen < elen) return 0;
  const char *fext = filename + (flen - elen);
  for (i=0; i < elen; i++) {
    char c1 = fext[i];
    char c2 = ext[i];
    if (c1 >= 'A' && c1 <= 'Z') c1 += ('a' - 'A');
    if (c2 >= 'A' && c2 <= 'Z') c2 += ('a' - 'A');
    if (c1 != c2) return 0;
  }
  return 1;
}

static const char *const enc_names[] = {
  "UTF-8",
  "WINDOWS-1252",
  "WINDOWS-1250",
  "ISO-8859-1",
  "ISO-8859-15",
  "CP850",
  "CP437",
  "MACROMAN",
  NULL
};

#define AGN_TAG_BOOL       " [boolean]"
#define AGN_TAG_COMPLEX_RE " [complex_re]"
#define AGN_TAG_COMPLEX_IM " [complex_im]"

#define AGN_UNDEFINED_SENTINEL (-9.0e18)

/* Check and strip metadata suffix from variable label */
static int check_and_strip_tag (const char *label, const char *tag, char *clean_buf, size_t bufsz) {
  if (!label) {
    if (clean_buf && bufsz > 0) clean_buf[0] = '\0';
    return 0;
  }
  size_t llen = strlen(label);
  size_t tlen = strlen(tag);
  if (llen >= tlen && strcmp(label + (llen - tlen), tag) == 0) {
    if (clean_buf && bufsz > 0) {
      size_t copy_len = llen - tlen;
      if (copy_len >= bufsz) copy_len = bufsz - 1;
      memcpy(clean_buf, label, copy_len);
      clean_buf[copy_len] = '\0';
    }
    return 1;
  }
  const char *trimmed_tag = tag + 1; /* "[boolean]", "[complex]", or "[complex_im]" */
  if (strcmp(label, trimmed_tag) == 0) {
    if (clean_buf && bufsz > 0) clean_buf[0] = '\0';
    return 1;
  }
  if (clean_buf && bufsz > 0) {
    strncpy(clean_buf, label, bufsz - 1);
    clean_buf[bufsz - 1] = '\0';
  }
  return 0;
}

/* Maps string -> 1-based integer ID (returns 0 if unknown) */
static int enc_to_id (const char *name) {
  int i;
  for (i=0; enc_names[i] != NULL; i++) {
    if (tools_streq_ci(name, enc_names[i])) {
      return i + 1;
    }
  }
  return 0;
}

/* Maps 1-based integer ID -> static C string literal (returns NULL if 0) */
static const char *id_to_enc (int id) {
  if (id >= 1 && id <= (int)(sizeof(enc_names) / sizeof(enc_names[0])) - 1) {
    return enc_names[id - 1];
  }
  return NULL;
}

#define AGN_MAXFIELDS 16*1024

/* Theoretically an SPSS .sav file can have 2,147,483,647 = 2^31-1 columns */
static int *aux_checkreadoptions (lua_State *L, int pos, int *nargs, int *enc_id,
                                  int *row_start, int *row_end, const char *procname) {
  int checkoptions = 3;  /* fields, encoding, rows */
  int *fields = NULL;
  *enc_id = 0;
  *row_start = 0;
  *row_end = 0;
  while (checkoptions-- && *nargs >= pos && lua_ispair(L, *nargs)) {
    agn_pairgetiall(L, *nargs);
    if (agn_isstring(L, -2)) {
      const char *option = agn_tostring(L, -2);
      if (tools_streq(option, "fields")) {
        int i, fpos;
        if (!lua_istable(L, -1)) {
          luaL_error(L, "Error in " LUA_QS ": table expected with " LUA_QS " option.", procname, "fields");
        }
        size_t size = luaL_getn(L, -1);
        if (size == 0) {
          luaL_error(L, "Error in " LUA_QS ": non-empty table expected with " LUA_QS " option.", procname, "fields");
        }
        fields = agn_malloc(L, AGN_MAXFIELDS * sizeof(int), "readstat.load", NULL);
        memset(fields, 0, AGN_MAXFIELDS * sizeof(int));
        for (i = 1; i <= (int)size; i++) {
          fpos = (int)agn_getinumber(L, -1, i);
          fpos = tools_posrelat(fpos, size);
          if (fpos < 1 || fpos > AGN_MAXFIELDS) {
            agn_poptoptwo(L);
            xfree(fields);
            luaL_error(L, "Error in " LUA_QS ": field %d is out-of-range.", procname, fpos);
            return NULL;
          }
          fields[fpos - 1] = i;
        }
      } else if (enc_id && tools_streq(option, "encoding")) {
        if (!agn_isstring(L, -1)) {
          agn_poptoptwo(L);
          xfree(fields);
          luaL_error(L, "Error in " LUA_QS ": string expected with " LUA_QS " option.", procname, "encoding");
          return NULL;
        }
        *enc_id = enc_to_id(agn_tostring(L, -1));
        if (*enc_id == 0) {
          agn_poptoptwo(L);
          xfree(fields);
          luaL_error(L, "Error in " LUA_QS ": unknown encoding.", procname);
          return NULL;
        }
      } else if (row_start && row_end && tools_streqx(option, "rows", "row", NULL)) {
        if (lua_isnumber(L, -1)) {
          int r = (int)lua_tointeger(L, -1);
          if (r == 0) {
            agn_poptoptwo(L);
            xfree(fields);
            luaL_error(L, "Error in " LUA_QS ": row index cannot be 0.", procname);
            return NULL;
          }
          *row_start = r;
          *row_end = r;
        } else if (lua_istable(L, -1)) {
          size_t sz = luaL_getn(L, -1);
          if (sz != 2) {
            agn_poptoptwo(L);
            xfree(fields);
            luaL_error(L, "Error in " LUA_QS ": [start, end] pair expected with " LUA_QS " option.", procname, option);
            return NULL;
          }
          *row_start = (int)agn_getinumber(L, -1, 1);
          *row_end   = (int)agn_getinumber(L, -1, 2);
          if (*row_start == 0 || *row_end == 0) {
            agn_poptoptwo(L);
            xfree(fields);
            luaL_error(L, "Error in " LUA_QS ": row indices cannot be 0.", procname);
            return NULL;
          }
        } else {
          agn_poptoptwo(L);
          xfree(fields);
          luaL_error(L, "Error in " LUA_QS ": integer or [start, end] table expected with " LUA_QS " option.", procname, option);
          return NULL;
        }
      } else {
        agn_poptoptwo(L);
        xfree(fields);
        luaL_error(L, "Error in " LUA_QS ": unknown option " LUA_QS ".", procname, option);
        return NULL;
      }
    }
    (*nargs)--;
    lua_pop(L, 2);
  }
  return fields;
}

/* Context structure to keep track of our Lua state and tables */
typedef struct {
  lua_State *L;
  int columns_count;
  int *fields;
  int logical_col_count;
  int skipped_im_cols;
  int col_map[AGN_MAXFIELDS];      /* raw 0-based var_index -> 1-based logical column (0 = skip) */
  uint8_t col_kind[AGN_MAXFIELDS]; /* 0 = normal, 1 = bool, 2 = complex_re, 3 = complex_im */
  double pending_re;               /* buffered real part for current cell */
  int has_pending_re;
  int row_start;                   /* 1-based inclusive start row (0 = no filter) */
  int row_end;                     /* 1-based inclusive end row (0 = no filter) */
  int total_rows;                  /* total rows reported by metadata */
  int rows_returned;               /* count of rows actually populated */
} l_readstat_ctx_t;

/* Callback 1: Required placeholder for modern metadata sequence */
static int handle_metadata (readstat_metadata_t *metadata, void *user_ctx) {
  l_readstat_ctx_t *ctx = (l_readstat_ctx_t *)user_ctx;
  lua_State *L = ctx->L;
  int obs_count = readstat_get_row_count(metadata);
  int var_count = readstat_get_var_count(metadata);
  ctx->total_rows = obs_count;
  if (ctx->row_start != 0 && obs_count > 0) {
    if (ctx->row_start < 0) ctx->row_start = obs_count + ctx->row_start + 1;
    if (ctx->row_end < 0)   ctx->row_end   = obs_count + ctx->row_end + 1;
    if (ctx->row_start < 1) ctx->row_start = 1;
    if (ctx->row_end > obs_count) ctx->row_end = obs_count;
  }
  if (ctx->fields) {
    int i, valid_count = 0;
    int limit = (var_count < AGN_MAXFIELDS) ? var_count : AGN_MAXFIELDS;
    for (i = 0; i < limit; i++) {
      if (ctx->fields[i] > 0) valid_count++;
    }
    var_count = valid_count;
  }
  lua_pushstring(L, "rows");
  lua_pushinteger(L, obs_count);
  lua_settable(L, -3);
  lua_pushstring(L, "columns");
  lua_pushinteger(L, var_count);
  lua_settable(L, -3);
  const char *compstr = "none";  /* 7.12.7 extension */
  readstat_compress_t comp = readstat_get_compression(metadata);
  switch (comp) {
    case READSTAT_COMPRESS_ROWS:
      compstr = "rows";
      break;
    case READSTAT_COMPRESS_BINARY:
      compstr = "binary";
      break;
    case READSTAT_COMPRESS_NONE:
    default:
      compstr = "none";
      break;
  }
  lua_pushstring(L, "compression");
  lua_pushstring(L, compstr);
  lua_settable(L, -3);
  return READSTAT_HANDLER_OK;
}

/* Callback 2: Handles Metadata (Variables) - Integrates your original layout with explicit missing information blocks */
static int handle_variable (int index, readstat_variable_t *variable,
                            const char *val_labels, void *user_ctx) {
  l_readstat_ctx_t *ctx = (l_readstat_ctx_t *)user_ctx;
  lua_State *L = ctx->L;
  if (index >= AGN_MAXFIELDS) {
    xfree(ctx->fields);
    luaL_error(L, "Error in " LUA_QS ": column %d out-of-range.", "readstat.load", index + 1);
  }
  const char *var_name = readstat_variable_get_name(variable);
  const char *var_label = readstat_variable_get_label(variable);
  readstat_type_t var_type = readstat_variable_get_type(variable);
  char clean_label[1024];
  int is_bool = check_and_strip_tag(var_label, AGN_TAG_BOOL, clean_label, sizeof(clean_label));
  int is_cmplx_re = (!is_bool) && check_and_strip_tag(var_label, AGN_TAG_COMPLEX_RE, clean_label, sizeof(clean_label));
  int is_cmplx_im = (!is_bool && !is_cmplx_re) && check_and_strip_tag(var_label, AGN_TAG_COMPLEX_IM, clean_label, sizeof(clean_label));
  if (is_cmplx_im) {
    ctx->col_kind[index] = 3;
    ctx->col_map[index] = ctx->logical_col_count; /* same logical col as preceding real part */
    ctx->skipped_im_cols++;
    return READSTAT_HANDLER_OK;
  }
  /* Strip _re / _RE suffix from complex variable names so round-trips restore original name */
  char clean_name[256];
  const char *final_var_name = var_name;
  if (is_cmplx_re && var_name) {
    size_t nlen = strlen(var_name);
    if (nlen > 3 && strcasecmp(var_name + (nlen - 3), "_re") == 0) {
      size_t copy_len = (nlen - 3 < sizeof(clean_name) - 1) ? (nlen - 3) : (sizeof(clean_name) - 1);
      memcpy(clean_name, var_name, copy_len);
      clean_name[copy_len] = '\0';
      final_var_name = clean_name;
    }
  }
  ctx->logical_col_count++;
  int logical_idx = ctx->logical_col_count;
  ctx->col_kind[index] = is_bool ? 1 : (is_cmplx_re ? 2 : 0);
  int idx = logical_idx;
  if (ctx->fields) {
    int pos = ctx->fields[logical_idx - 1];
    if (pos == 0) {
      ctx->col_map[index] = 0;
      return READSTAT_HANDLER_OK;
    }
    idx = pos;
  }
  ctx->col_map[index] = idx;
  /* Get 'variables' sub-table using your readable string label */
  luaL_checkstack(L, 6, "not enough stack space");
  lua_pushstring(L, "variables");
  lua_gettable(L, -2);
  lua_pushinteger(L, idx);  /* Lua 1-indexed */
  lua_newtable(L);
  /* 1. Variable Name */
  lua_pushstring(L, "name");
  lua_pushstring(L, final_var_name);
  lua_settable(L, -3);
  /* 2. Variable Description Label */
  lua_pushstring(L, "label");
  lua_pushstring(L, clean_label);
  lua_settable(L, -3);
  /* 3. Variable Value Type */
  lua_pushstring(L, "type");
  if (is_bool) {
    lua_pushstring(L, "boolean");
  } else if (is_cmplx_re) {
    lua_pushstring(L, "complex");
  } else if (var_type == READSTAT_TYPE_STRING || var_type == READSTAT_TYPE_STRING_REF) {
    lua_pushstring(L, "string");
  } else if (var_type == READSTAT_TYPE_DOUBLE || var_type == READSTAT_TYPE_FLOAT ||
             var_type == READSTAT_TYPE_INT32  || var_type == READSTAT_TYPE_INT16 ||
             var_type == READSTAT_TYPE_INT8) {
    lua_pushstring(L, "numeric");
  } else {
    lua_pushstring(L, "unknown");
  }
  lua_settable(L, -3);
  /* 4a. Track value label mapping dictionary name */
  lua_pushstring(L, "value_labels");
  lua_pushstring(L, val_labels ? val_labels : "");
  lua_settable(L, -3);
  /* 4b. Variable Display Format (e.g. "F8.0", "F8.2", "A20", "DATE11"), 7.12.7 extension */
  const char *var_format = readstat_variable_get_format(variable);
  if (var_format && var_format[0] != '\0') {
    luaL_checkstack(L, 2, "not enough stack space");
    lua_pushstring(L, "format");
    lua_pushstring(L, var_format);
    lua_settable(L, -3);
  }
  /* 5. EXPLICIT MISSING VALUES DEFINITIONS REGION */
  int missing_count = readstat_variable_get_missing_ranges_count(variable);
  if (missing_count > 0) {
    int i;
    lua_pushstring(L, "missing_rules");
    lua_newtable(L);
    for (i = 0; i < missing_count; i++) {
      readstat_value_t lo_val = readstat_variable_get_missing_range_lo(variable, i);
      readstat_value_t hi_val = readstat_variable_get_missing_range_hi(variable, i);
      lua_pushinteger(L, i + 1);
      lua_newtable(L);
      readstat_type_t type = readstat_value_type(lo_val);
      if (type == READSTAT_TYPE_DOUBLE || type == READSTAT_TYPE_FLOAT) {
        double lo = readstat_double_value(lo_val);
        double hi = readstat_double_value(hi_val);
        if (lo == hi) {
          lua_pushstring(L, "type");  lua_pushstring(L, "discrete"); lua_settable(L, -3);
          lua_pushstring(L, "value"); lua_pushnumber(L, lo);         lua_settable(L, -3);
        } else {
          lua_pushstring(L, "type"); lua_pushstring(L, "range");    lua_settable(L, -3);
          lua_pushstring(L, "lo");   lua_pushnumber(L, lo);         lua_settable(L, -3);
          lua_pushstring(L, "hi");   lua_pushnumber(L, hi);         lua_settable(L, -3);
        }
      } else if (type == READSTAT_TYPE_STRING) {
        lua_pushstring(L, "type");  lua_pushstring(L, "discrete"); lua_settable(L, -3);
        lua_pushstring(L, "value"); lua_pushstring(L, readstat_string_value(lo_val)); lua_settable(L, -3);
      }
      lua_settable(L, -3);
    }
    lua_settable(L, -3);
  }
  lua_settable(L, -3);
  lua_pop(L, 1);  /* Pop 'variables' sub-table */
  ctx->columns_count++;
  return READSTAT_HANDLER_OK;
}

/* Callback 3: Handles Value Labels - maps all dictionary variants using original layout format */
static int handle_value_label (const char *val_labels, readstat_value_t value,
                               const char *label, void *user_ctx) {
  l_readstat_ctx_t *ctx = (l_readstat_ctx_t *)user_ctx;
  lua_State *L = ctx->L;
  /* Get 'value_labels' sub-table using your readable string label */
  luaL_checkstack(L, 5, "not enough stack space");
  lua_pushstring(L, "value_labels");
  lua_gettable(L, -2);
  lua_pushstring(L, val_labels);
  lua_rawget(L, -2);
  if (lua_isnil(L, -1)) {
    lua_pop(L, 1);
    luaL_checkstack(L, 3, "not enough stack space");
    lua_newtable(L);
    lua_pushstring(L, val_labels);
    lua_pushvalue(L, -2);
    lua_rawset(L, -4);
  }
  readstat_type_t type = readstat_value_type(value);
  if (type == READSTAT_TYPE_STRING || type == READSTAT_TYPE_STRING_REF) {  /* added 7.12.11 */
    lua_pushstring(L, readstat_string_value(value));
  } else if (type == READSTAT_TYPE_INT32 || type == READSTAT_TYPE_INT16 ||
             type == READSTAT_TYPE_INT8) {  /* added 7.12.11 */
    lua_pushinteger(L, readstat_int32_value(value));
  } else {
    lua_pushnumber(L, readstat_double_value(value));
  }
  lua_pushstring(L, label);
  lua_rawset(L, -3);
  lua_pop(L, 2);
  return READSTAT_HANDLER_OK;
}

/* Callback 4: Handles Row Data - Merges complex pairs, preserves Booleans, and supports row slicing */
/* Helper: Check if a ReadStat value represents Agena undefined (NaN) */
static int is_undefined_value (readstat_value_t value, readstat_variable_t *variable) {
  (void)variable;
  if (readstat_value_is_tagged_missing(value)) {
    char tag = readstat_value_tag(value);
    return (tag == 'u' || tag == 'U');
  }
  if (!readstat_value_is_system_missing(value)) {
    readstat_type_t t = readstat_value_type(value);
    if (t == READSTAT_TYPE_DOUBLE || t == READSTAT_TYPE_FLOAT) {
      double d = readstat_double_value(value);
      if (isnan(d) || (isfinite(d) && d <= -8.999999e18 && d >= -9.000001e18)) {
        return 1;
      }
    }
  }
  return 0;
}

/* Helper: Check if a ReadStat value represents Stata-tagged +infinity ('i') */
static int is_tagged_pos_inf (readstat_value_t value) {
  if (readstat_value_is_tagged_missing(value)) {
    char tag = readstat_value_tag(value);
    if (tag == 'i' || tag == 'I') {
      return 1;
    }
  }
  return 0;
}

/* Callback 4: Handles Row Data - Merges complex pairs, preserves Booleans & undefined */
static int handle_data (int row_index, readstat_variable_t *variable, readstat_value_t value, void *user_ctx) {
  l_readstat_ctx_t *ctx = (l_readstat_ctx_t *)user_ctx;
  lua_State *L = ctx->L;
  int var_index = readstat_variable_get_index(variable);
  if (var_index < 0 || var_index >= AGN_MAXFIELDS) return READSTAT_HANDLER_OK;
  int row_1based = row_index + 1;
  if (ctx->row_start != 0) {
    if (row_1based > ctx->row_end) {
      return READSTAT_HANDLER_ABORT;
    }
    if (row_1based < ctx->row_start) {
      return READSTAT_HANDLER_OK;
    }
    row_1based = row_1based - ctx->row_start + 1;
  }
  if (row_1based > ctx->rows_returned) {
    ctx->rows_returned = row_1based;
  }
  int idx = ctx->col_map[var_index];
  uint8_t kind = ctx->col_kind[var_index];
  if (idx == 0) return READSTAT_HANDLER_OK;
  int is_undef = is_undefined_value(value, variable);
  int is_pos_inf = is_tagged_pos_inf(value);
  /* Buffer real part of complex number until the adjacent imaginary column arrives */
  if (kind == 2) {
    if (is_undef) {
      ctx->pending_re = AGN_NAN;
      ctx->has_pending_re = 1;
    } else if (is_pos_inf) {
      ctx->pending_re = INFINITY;
      ctx->has_pending_re = 1;
    } else if (readstat_value_is_missing(value, variable)) {
      ctx->has_pending_re = 0;
    } else {
      ctx->pending_re = readstat_double_value(value);
      ctx->has_pending_re = 1;
    }
    return READSTAT_HANDLER_OK;
  }
  luaL_checkstack(L, 4, "not enough stack space");
  lua_pushliteral(L, "data");
  lua_gettable(L, -2);
  lua_pushinteger(L, row_1based);
  lua_rawget(L, -2);
  if (lua_isnil(L, -1)) {
    lua_pop(L, 1);
    luaL_checkstack(L, 3, "not enough stack space");
    lua_newtable(L);
    lua_pushinteger(L, row_1based);
    lua_pushvalue(L, -2);
    lua_rawset(L, -4);
  }
  lua_pushinteger(L, idx);
  readstat_type_t type = readstat_value_type(value);
  if (kind == 3) {
    if (!ctx->has_pending_re || (!is_undef && !is_pos_inf && readstat_value_is_missing(value, variable))) {
      lua_pushnil(L);
    } else {
      double im = is_undef ? AGN_NAN : (is_pos_inf ? INFINITY : readstat_double_value(value));
      agn_pushcomplex(L, ctx->pending_re, im);
    }
    ctx->has_pending_re = 0;
  } else if (is_undef) {
    lua_pushnumber(L, AGN_NAN);
  } else if (is_tagged_pos_inf(value)) {
    lua_pushnumber(L, INFINITY);
  } else if (readstat_value_is_missing(value, variable)) {
    lua_pushnil(L);
  } else if (kind == 1) {
    if (type == READSTAT_TYPE_DOUBLE || type == READSTAT_TYPE_FLOAT) {
      double d = readstat_double_value(value);
      if (d < 0.0) lua_pushfail(L);
      else lua_pushboolean(L, d != 0.0);
    } else if (type == READSTAT_TYPE_INT32 || type == READSTAT_TYPE_INT16 || type == READSTAT_TYPE_INT8) {
      int32_t iv = readstat_int32_value(value);
      if (iv < 0) lua_pushfail(L);
      else lua_pushboolean(L, iv != 0);
    } else {
      lua_pushnil(L);
    }
  } else if (type == READSTAT_TYPE_STRING || type == READSTAT_TYPE_STRING_REF) {
    lua_pushstring(L, readstat_string_value(value));
  } else if (type == READSTAT_TYPE_DOUBLE || type == READSTAT_TYPE_FLOAT) {
    lua_pushnumber(L, readstat_double_value(value));
  } else if (type == READSTAT_TYPE_INT32 || type == READSTAT_TYPE_INT16 || type == READSTAT_TYPE_INT8) {
    lua_pushinteger(L, readstat_int32_value(value));
  } else {
    lua_pushnil(L);
  }
  lua_rawset(L, -3);
  lua_pop(L, 2);
  return READSTAT_HANDLER_OK;
}


#ifdef __OS2__
static int agn_rs_open (const char *path, void *io_ctx) {
  FILE *f = fopen(path, "rb");
  if (!f) return -1;
  *(FILE **)io_ctx = f;
  return 0;
}

static int agn_rs_close (void *io_ctx) {
  FILE *f = *(FILE **)io_ctx;
  return f ? fclose(f) : 0;
}

static readstat_off_t agn_rs_seek (readstat_off_t offset, readstat_io_flags_t whence, void *io_ctx) {
  FILE *f = *(FILE **)io_ctx;
  int origin = (whence == READSTAT_SEEK_CUR) ? SEEK_CUR : ((whence == READSTAT_SEEK_END) ? SEEK_END : SEEK_SET);
  if (!f || fseek(f, (long)offset, origin) != 0) return -1;
  return (readstat_off_t)ftell(f);
}

static ssize_t agn_rs_read (void *buf, size_t nbytes, void *io_ctx) {
  FILE *f = *(FILE **)io_ctx;
  return f ? (ssize_t)fread(buf, 1, nbytes, f) : -1;
}

static readstat_error_t agn_rs_update (long file_size, readstat_progress_handler progress_handler, void *user_ctx, void *io_ctx) {
  FILE *f = *(FILE **)io_ctx;
  if (!progress_handler || !f) return READSTAT_OK;
  long pos = ftell(f);
  double progress = (file_size > 0 && pos >= 0) ? ((double)pos / (double)file_size) : 0.0;
  return progress_handler(progress, user_ctx) ? READSTAT_ERROR_USER_ABORT : READSTAT_OK;
}
#endif

/* ********************************************************************************************* */
/* * readstat.load                                                                             * */
/* ********************************************************************************************* */

/* Main parsing wrapper: readstat.load("file.sav"), for `readstat.read` wrapper see `lib/readstat.agn` */
static int readstat_load (lua_State *L) {
  int *fields, encoding, row_start = 0, row_end = 0, nargs = lua_gettop(L);
  const char *filename = luaL_checkstring(L, 1);
  if (!tools_exists(filename)) {
    luaL_error(L, "Error in " LUA_QS ": file does not exist, is inaccessible or of wrong format.", "readstat.load");
  }
  fields = aux_checkreadoptions(L, 2, &nargs, &encoding, &row_start, &row_end, "readstat.load");
  readstat_parser_t *parser = readstat_parser_init();
  if (encoding > 0) {
    readstat_set_file_character_encoding(parser, id_to_enc(encoding));
  }
  readstat_set_metadata_handler(parser, &handle_metadata);
  readstat_set_variable_handler(parser, &handle_variable);
  readstat_set_value_handler(parser, &handle_data);
  readstat_set_value_label_handler(parser, &handle_value_label);
  /* Create master return table: data = [] */
  luaL_checkstack(L, 3, "not enough stack space");
  lua_newtable(L);
  /* data.variables = [] */
  lua_pushstring(L, "variables");
  lua_newtable(L);
  lua_settable(L, -3);
  /* data.rows = [] */
  lua_pushstring(L, "data");
  lua_newtable(L);
  lua_settable(L, -3);
  /* data.value_labels = [] */
  lua_pushstring(L, "value_labels");
  lua_newtable(L);
  lua_settable(L, -3);
  l_readstat_ctx_t ctx;
  memset(&ctx, 0, sizeof(ctx));
  ctx.L = L;
  ctx.fields = fields;
  ctx.row_start = row_start;
  ctx.row_end = row_end;
  readstat_error_t error;
#ifdef __OS2__
  /* we need to explicitly open the file in binary mode */
  FILE *io_fp = NULL;
  readstat_set_open_handler(parser, agn_rs_open);
  readstat_set_close_handler(parser, agn_rs_close);
  readstat_set_read_handler(parser, agn_rs_read);
  readstat_set_seek_handler(parser, agn_rs_seek);
  readstat_set_update_handler(parser, agn_rs_update);
  readstat_set_io_ctx(parser, &io_fp);
#endif
  if (is_dta_file(filename)) {
    error = readstat_parse_dta(parser, filename, &ctx);
  } else if (has_ext_ci(filename, ".sas7bdat")) {
    error = readstat_parse_sas7bdat(parser, filename, &ctx);
  } else if (has_ext_ci(filename, ".sas7bcat")) {
    error = readstat_parse_sas7bcat(parser, filename, &ctx);
  } else if (has_ext_ci(filename, ".xpt")) {
    error = readstat_parse_xport(parser, filename, &ctx);
  } else if (has_ext_ci(filename, ".por")) {
    error = readstat_parse_por(parser, filename, &ctx);
  } else {
    /* Handles .sav and .zsav */
    error = readstat_parse_sav(parser, filename, &ctx);
  }
  readstat_parser_free(parser);
  xfree(fields);
  if (error == READSTAT_ERROR_USER_ABORT && ctx.row_start != 0) {
    error = READSTAT_OK;
  }
  if (error != READSTAT_OK) {
    luaL_error(L, "Error in " LUA_QS ": %s.", "readstat.load", readstat_error_message(error));
  }
  if (ctx.skipped_im_cols > 0) {
    lua_pushstring(L, "columns");
    lua_pushinteger(L, ctx.columns_count);
    lua_settable(L, -3);
  }
  if (ctx.row_start != 0) {
    lua_pushstring(L, "rows");
    lua_pushinteger(L, ctx.rows_returned);
    lua_settable(L, -3);
  }
  return 1;
}

/* Main writing wrapper: readstat.save(data_table, "output.sav") */

/* Callback: Low-level disk stream writer callback */

#if (defined(_WIN32) && !defined(_WIN64)) || defined(__SOLARIS) || defined(__OS2__) || \
    (defined(__linux__) && (defined(__i386__) || defined(__ILP32__))) || \
    (defined(__ARMCPU) && defined(__linux__) && defined(IS32BIT))
int handle_write (const void *pos, unsigned int len, void *user_ctx) {
  FILE *f = (FILE *)user_ctx;
  return (int)fwrite(pos, 1, len, f);
}
#else
#ifdef _WIN64
ssize_t handle_write (const void *pos, size_t len, void *user_ctx) {
#else
long int handle_write (const void *pos, size_t len, void *user_ctx) {
#endif
  FILE *f = (FILE *)user_ctx;
  return (ssize_t)fwrite(pos, 1, len, f);
}
#endif

static readstat_type_t detect_dta_numeric_type (lua_State *L, int data_tbl_idx, int row_count, int col_idx) {
  int all_integers = 1;
  int fits_float = 1;
  double min_val = DBL_MAX;
  double max_val = -DBL_MAX;
  int has_non_missing = 0;
  int r;
  for (r = 1; r <= row_count; r++) {
    lua_rawgeti(L, data_tbl_idx, r);
    if (lua_istable(L, -1)) {
      lua_rawgeti(L, -1, col_idx);
      if (!lua_isnil(L, -1)) {
        int exception = 0;
        lua_Number n = lua_isfail(L, -1) ? -1 :
                       (lua_isboolean(L, -1) ? lua_toboolean(L, -1) : agn_tonumberx(L, -1, &exception));
        if (!exception && !isnan((double)n)) {
          double v = (double)n;
          has_non_missing = 1;
          if (v < min_val) min_val = v;
          if (v > max_val) max_val = v;
          if (all_integers && floor(v) != v) {
            all_integers = 0;
          }
          if (fits_float && !tools_fitsinfloat32(v)) {
            fits_float = 0;
          }
        }
      }
      lua_pop(L, 1); /* pop cell */
    }
    lua_pop(L, 1); /* pop row */
  }
  if (!has_non_missing) {
    return READSTAT_TYPE_INT8;
  }
  if (all_integers) {
    if (min_val >= -127.0 && max_val <= 100.0) return READSTAT_TYPE_INT8;
    if (min_val >= -32767.0 && max_val <= 32740.0) return READSTAT_TYPE_INT16;
    if (min_val >= -2147483647.0 && max_val <= 2147483620.0) return READSTAT_TYPE_INT32;
  }
  if (fits_float && min_val >= -1.7e38 && max_val <= 1.7e38) {
    return READSTAT_TYPE_FLOAT;
  }
  return READSTAT_TYPE_DOUBLE;
}

static void sanitize_xpt_name (const char *src, char out[9]) {
  const char *in = (src && src[0] != '\0') ? src : "UNKNOWN";
  size_t i, j = 0;
  for (i=0; in[i] != '\0' && j < 8; i++) {
    unsigned char ch = (unsigned char)in[i];
    if (ch >= 'a' && ch <= 'z') {
      out[j++] = (char)(ch - ('a' - 'A'));
    } else if ((ch >= 'A' && ch <= 'Z') || (ch >= '0' && ch <= '9') || ch == '_') {
      /* First character in SAS cannot be a digit */
      if (j == 0 && ch >= '0' && ch <= '9') {
        out[j++] = '_';
        if (j < 8) out[j++] = (char)ch;
      } else {
        out[j++] = (char)ch;
      }
    } else {
      out[j++] = '_';
    }
  }
  if (j == 0) {
    out[j++] = 'V';
  }
  out[j] = '\0';
}

/* Main writing wrapper: readstat.write("output.sav", data_table) */
static int aux_checksaveoptions (lua_State *L, int pos, int *nargs, readstat_compress_t *compression, int *dta_version, const char *procname) {
  int checkoptions, rc;
  rc = 0;
  /* default compression if no option has been given or there is no compression field */
  *compression = READSTAT_COMPRESS_ROWS;
  *dta_version = 118;  /* Default Stata 14/15+ UTF-8 format */
  lua_pushstring(L, "compression");
  lua_gettable(L, 1);  /* Get compression field */
  if (agn_isstring(L, -1)) {
    const char *comp = agn_tostring(L, -1);
    if (tools_streq(comp, "rows")) {  /* standard .sav bytecode compression */
      *compression = READSTAT_COMPRESS_ROWS;
    } else if (tools_streq(comp, "binary")) {  /* ZLIB block compression, typically .zsav */
      *compression = READSTAT_COMPRESS_BINARY;
    } else if (tools_streq(comp, "none")) {  /* Uncompressed, largest file */
      *compression = READSTAT_COMPRESS_NONE;
    } else {
      luaL_error(L, "Error in " LUA_QS ": unknown compression " LUA_QS ".", procname, comp);
    }
  }
  lua_pop(L, 1);
  checkoptions = 2;  /* check n options; CHANGE THIS if you add/delete options */
  /* check for properly allocated slots will be done by agn_pairgetiall() */
  while (checkoptions-- && *nargs >= pos && lua_ispair(L, *nargs)) {
    agn_pairgetiall(L, *nargs);  /* get left, right value, set to stack index -2, -1, 7.7.8 */
    if (agn_isstring(L, -2)) {
      const char *option = agn_tostring(L, -2);
      if (tools_streqx(option, "compression", "compress", NULL)) {  /* 7.12.12 "compress" extension */
        const char *comp = agn_checkstring(L, -1);
        if (tools_streq(comp, "none")) {
          *compression = READSTAT_COMPRESS_NONE;  /* no compression */
        } else if (tools_streqx(comp, "binary", "zlib", NULL)) {  /* zlib compression */
          *compression = READSTAT_COMPRESS_BINARY;
        } else if (tools_streqx(comp, "rows", "default", NULL)) {
          *compression = READSTAT_COMPRESS_ROWS;
        } else {
          luaL_error(L, "Error in " LUA_QS ": unknown compression " LUA_QS ".", procname, comp);
        }
      } else if (tools_streq(option, "version")) {
        *dta_version = (int)agn_checkinteger(L, -1);
      } else {
        agn_poptoptwo(L);
        luaL_error(L, "Error in " LUA_QS ": unknown option " LUA_QS ".", procname, option);
      }
    }
    /* do not call lua_settop as it would corrupt the argument stack since we have already pushed values */
    (*nargs)--;
    agn_poptoptwo(L);
  }
  return rc;
}

/* Helper: Append metadata tag suffix to variable label */
static void format_tagged_label (const char *base_label, const char *tag, char *out_buf, size_t bufsz) {
  if (!out_buf || bufsz == 0) return;
  if (base_label && base_label[0] != '\0') {
    snprintf(out_buf, bufsz, "%s%s", base_label, tag);
  } else {
    snprintf(out_buf, bufsz, "%s", tag + 1);
  }
}

/* Helper: Scan column i (1-based) in data table for any NaN / undefined value */
static int column_has_undefined (lua_State *L, int data_tbl_idx, int row_count, int col_idx) {
  int r;
  for (r = 1; r <= row_count; r++) {
    lua_rawgeti(L, data_tbl_idx, r);
    if (lua_istable(L, -1)) {
      lua_rawgeti(L, -1, col_idx);
      if (!lua_isnil(L, -1)) {
        if (agn_iscomplex(L, -1)) {
          double re = 0.0, im = 0.0;
          if (agn_getcmplxparts(L, -1, &re, &im) && (isnan(re) || isnan(im))) {
            lua_pop(L, 2);
            return 1;
          }
        } else if (lua_isnumber(L, -1)) {
          double d = (double)lua_tonumber(L, -1);
          if (isnan(d)) {
            lua_pop(L, 2);
            return 1;
          }
        }
      }
      lua_pop(L, 1);
    }
    lua_pop(L, 1);
  }
  return 0;
}

/* Helper: Write undefined (NaN) for current format */
static void insert_undefined_value (readstat_writer_t *writer, readstat_variable_t *variable, int undef_mode) {
  if (undef_mode == 1) {
    readstat_insert_tagged_missing_value(writer, variable, 'u');
  } else if (undef_mode == 2) {
    readstat_insert_tagged_missing_value(writer, variable, 'U');
  } else {
    readstat_insert_double_value(writer, variable, AGN_UNDEFINED_SENTINEL);
  }
}

/* ********************************************************************************************* */
/* * readstat.write                                                                            * */
/* ********************************************************************************************* */

static int readstat_write (lua_State *L) {
  const char *filename = luaL_checkstring(L, 2);
  int is_dta = is_dta_file(filename);
  int is_xpt = has_ext_ci(filename, ".xpt");
  int is_por = has_ext_ci(filename, ".por");
  int is_sas = has_ext_ci(filename, ".sas7bdat") || is_xpt;
  luaL_checktype(L, 1, LUA_TTABLE);
  int nargs = lua_gettop(L);
  readstat_compress_t compression = READSTAT_COMPRESS_ROWS;
  int dta_version = 118;
  aux_checksaveoptions(L, 3, &nargs, &compression, &dta_version, "readstat.write");
  FILE *f = fopen(filename, "wb");
  if (!f) {
    luaL_error(L, "Error in " LUA_QS ": cannot open output file for writing.", "readstat.write");
    return 1;
  }
  readstat_writer_t *writer = readstat_writer_init();
  readstat_set_data_writer(writer, &handle_write);
  readstat_variable_t *variables_list[1000] = { NULL };
  readstat_variable_t *variables_im_list[1000] = { NULL };
  uint8_t variable_kinds[1000] = { 0 };
  char variable_categories[1000][256];
  memset(variable_categories, 0, sizeof(variable_categories));
  luaL_checkstack(L, 10, "not enough stack space");
  /* --- PHASE 1: EXTRACT VARIABLES & REGISTER SCHEMA --- */
  lua_pushstring(L, "variables");
  lua_gettable(L, 1);
  int var_count = 0;
  if (!lua_istable(L, -1)) {
    readstat_writer_free(writer);
    fclose(f);
    luaL_error(L, "Error in " LUA_QS ": input table is missing the " LUA_QS " field.", "readstat.write", "variables");
  } else {
    var_count = lua_rawlen(L, -1);
    if (var_count > 1000) {
      readstat_writer_free(writer);
      fclose(f);
      luaL_error(L, "Error in " LUA_QS ": only 1,000 columns allowed, got %d.", "readstat.write", var_count);
      return 1;
    }
    int i;
    for (i = 1; i <= var_count; i++) {
      lua_rawgeti(L, -1, i);
      if (lua_istable(L, -1)) {
        lua_pushstring(L, "name");
        lua_gettable(L, -2);
        const char *v_name = lua_tostring(L, -1);
        lua_pop(L, 1);
        lua_pushstring(L, "type");
        lua_gettable(L, -2);
        const char *v_type = lua_tostring(L, -1);
        lua_pop(L, 1);
        lua_pushstring(L, "label");
        lua_gettable(L, -2);
        const char *v_label = lua_tostring(L, -1);
        lua_pop(L, 1);
        lua_pushstring(L, "value_labels");
        lua_gettable(L, -2);
        const char *v_cats = lua_tostring(L, -1);
        if (v_cats) {
          strncpy(variable_categories[i - 1], v_cats, 255);
          variable_categories[i - 1][255] = '\0';
        }
        lua_pop(L, 1);
        lua_pushstring(L, "format");
        lua_gettable(L, -2);
        const char *v_format = lua_tostring(L, -1);
        lua_pop(L, 1);
        uint8_t kind = 0;
        readstat_type_t rs_type = READSTAT_TYPE_DOUBLE;
        size_t storage_width = 0;
        if (v_type && strcmp(v_type, "boolean") == 0) {
          kind = 1;
          rs_type = is_dta ? READSTAT_TYPE_INT8 : READSTAT_TYPE_DOUBLE;
        } else if (v_type && strcmp(v_type, "complex") == 0) {
          kind = 2;
          rs_type = READSTAT_TYPE_DOUBLE;
        } else if (v_type && strcmp(v_type, "string") == 0) {
          rs_type = READSTAT_TYPE_STRING;
          if (v_format && v_format[0] != '\0') {
            if ((v_format[0] == 'A' || v_format[0] == 'a') && v_format[1] != '\0') {
              long parsed = strtol(v_format + 1, NULL, 10);
              if (parsed > 0) storage_width = (size_t)parsed;
            } else if (v_format[0] == '%') {
              const char *p = v_format + 1;
              if (*p == '-' || *p == '~') p++;
              long parsed = strtol(p, NULL, 10);
              if (parsed > 0) storage_width = (size_t)parsed;
            }
          }
          if (storage_width == 0) {
            storage_width = is_dta ? 244 : 255;
          }
        }
        variable_kinds[i - 1] = kind;
        if (is_dta && kind == 0 && rs_type == READSTAT_TYPE_DOUBLE) {
          lua_pushstring(L, "data");
          lua_gettable(L, 1);
          if (lua_istable(L, -1)) {
            int n_rows = lua_rawlen(L, -1);
            rs_type = detect_dta_numeric_type(L, lua_gettop(L), n_rows, i);
          }
          lua_pop(L, 1);
        }
        char raw_re_name[64];
        char safe_name[32];
        const char *final_name = v_name ? v_name : "UNKNOWN";
        if (kind == 2) {
          snprintf(raw_re_name, sizeof(raw_re_name), "%s_re", final_name);
          final_name = raw_re_name;
        }
        if (is_xpt || is_por) {
          if (kind == 2) {
            char short_base[16];
            sanitize_xpt_name(v_name ? v_name : "UNKNOWN", short_base);
            short_base[5] = '\0';
            snprintf(safe_name, sizeof(safe_name), "%s_RE", short_base);
          } else {
            sanitize_xpt_name(final_name, safe_name);
          }
          final_name = safe_name;
        }
        variables_list[i - 1] = readstat_add_variable(
            writer,
            final_name,
            rs_type,
            storage_width
        );

        int has_undef = 0;
        if (!is_dta && !is_sas && rs_type != READSTAT_TYPE_STRING) {
          lua_pushstring(L, "data");
          lua_gettable(L, 1);
          if (lua_istable(L, -1)) {
            int n_rows = lua_rawlen(L, -1);
            has_undef = column_has_undefined(L, lua_gettop(L), n_rows, i);
          }
          lua_pop(L, 1);
        }

        char tagged_label[1024];
        if (variables_list[i - 1]) {
          if (kind == 1) {
            format_tagged_label(v_label, AGN_TAG_BOOL, tagged_label, sizeof(tagged_label));
            readstat_variable_set_label(variables_list[i - 1], tagged_label);
          } else if (kind == 2) {
            format_tagged_label(v_label, AGN_TAG_COMPLEX_RE, tagged_label, sizeof(tagged_label));
            readstat_variable_set_label(variables_list[i - 1], tagged_label);
          } else if (v_label) {
            readstat_variable_set_label(variables_list[i - 1], v_label);
          }

          if (is_dta) {
            if (v_format && v_format[0] == '%') {
              readstat_variable_set_format(variables_list[i - 1], v_format);
            }
          } else if (is_sas) {
            if (v_format && v_format[0] != '\0' && v_format[0] != '%' && v_format[0] != 'A') {
              readstat_variable_set_format(variables_list[i - 1], v_format);
            }
          } else {
            if (v_format && v_format[0] != '\0') {
              readstat_variable_set_format(variables_list[i - 1], v_format);
            } else if (kind == 1) {
              readstat_variable_set_format(variables_list[i - 1], "F1.0");
            } else if (rs_type == READSTAT_TYPE_DOUBLE) {
              readstat_variable_set_format(variables_list[i - 1], "F8.4");
            } else if (rs_type == READSTAT_TYPE_STRING) {
              char default_fmt[32];
              snprintf(default_fmt, sizeof(default_fmt), "A%zu", storage_width);
              readstat_variable_set_format(variables_list[i - 1], default_fmt);
            }
          }
          lua_pushstring(L, "missing_rules");
          lua_gettable(L, -2);
          if (lua_istable(L, -1)) {
            int rule_count = lua_rawlen(L, -1);
            int r_idx;
            for (r_idx = 1; r_idx <= rule_count; r_idx++) {
              lua_rawgeti(L, -1, r_idx);
              if (lua_istable(L, -1)) {
                lua_pushstring(L, "type");
                lua_gettable(L, -2);
                const char *r_type = lua_tostring(L, -1);
                lua_pop(L, 1);
                if (rs_type == READSTAT_TYPE_STRING) {
                  lua_pushstring(L, "value");
                  lua_gettable(L, -2);
                  const char *r_val = lua_tostring(L, -1);
                  lua_pop(L, 1);
                  if (r_val) {
                    readstat_variable_add_missing_string_value(variables_list[i - 1], r_val);
                  }
                } else {
                  if (r_type && strcmp(r_type, "discrete") == 0) {
                    lua_pushstring(L, "value");
                    lua_gettable(L, -2);
                    double r_val = lua_tonumber(L, -1);
                    lua_pop(L, 1);
                    readstat_variable_add_missing_double_value(variables_list[i - 1], r_val);
                  } else if (r_type && strcmp(r_type, "range") == 0) {
                    lua_pushstring(L, "lo");
                    lua_gettable(L, -2);
                    double r_lo = lua_tonumber(L, -1);
                    lua_pop(L, 1);
                    lua_pushstring(L, "hi");
                    lua_gettable(L, -2);
                    double r_hi = lua_tonumber(L, -1);
                    lua_pop(L, 1);
                    readstat_variable_add_missing_double_range(variables_list[i - 1], r_lo, r_hi);
                  }
                }
              }
              lua_pop(L, 1);
            }
          }
          lua_pop(L, 1);

          if (has_undef && !is_por) {
            readstat_variable_add_missing_double_value(variables_list[i - 1], AGN_UNDEFINED_SENTINEL);
          }
        }
        if (kind == 2) {
          char raw_im_name[64];
          char safe_im_name[32];
          snprintf(raw_im_name, sizeof(raw_im_name), "%s_im", v_name ? v_name : "UNKNOWN");
          const char *final_im_name = raw_im_name;
          if (is_xpt || is_por) {
            char short_base[16];
            sanitize_xpt_name(v_name ? v_name : "UNKNOWN", short_base);
            short_base[5] = '\0';
            snprintf(safe_im_name, sizeof(safe_im_name), "%s_IM", short_base);
            final_im_name = safe_im_name;
          }
          variables_im_list[i - 1] = readstat_add_variable(
              writer,
              final_im_name,
              READSTAT_TYPE_DOUBLE,
              0
          );
          if (variables_im_list[i - 1]) {
            format_tagged_label(v_label, AGN_TAG_COMPLEX_IM, tagged_label, sizeof(tagged_label));
            readstat_variable_set_label(variables_im_list[i - 1], tagged_label);
            if (!is_dta && !is_sas) {
              if (v_format && v_format[0] != '\0') {
                readstat_variable_set_format(variables_im_list[i - 1], v_format);
              } else {
                readstat_variable_set_format(variables_im_list[i - 1], "F8.4");
              }
              if (has_undef) {
                readstat_variable_add_missing_double_value(variables_im_list[i - 1], AGN_UNDEFINED_SENTINEL);
              }
            }
          }
        }
      }
      lua_pop(L, 1);
    }
  }
  lua_pop(L, 1);
  /* --- PHASE 2: PARSE VALUE LABELS & BIND DIRECTLY TO VARIABLES --- */
  lua_pushstring(L, "value_labels");
  lua_gettable(L, 1);
  if (lua_istable(L, -1)) {
    char added_dicts[1000][256];
    int v, added_count = 0;
    memset(added_dicts, 0, sizeof(added_dicts));
    for (v = 0; v < var_count; v++) {
      if (variable_categories[v][0] != '\0' && variables_list[v] != NULL) {
        const char *dict_name = variable_categories[v];
        int already_added = 0;
        int d;
        for (d = 0; d < added_count; d++) {
          if (strcmp(added_dicts[d], dict_name) == 0) {
            already_added = 1;
            break;
          }
        }
        if (!already_added) {
          lua_pushstring(L, dict_name);
          lua_gettable(L, -2);
          if (lua_istable(L, -1)) {
            readstat_type_t lbl_type = is_dta ? READSTAT_TYPE_INT32 : READSTAT_TYPE_DOUBLE;
            readstat_label_set_t *label_set = readstat_add_label_set(writer, lbl_type, dict_name);
            if (label_set) {
              lua_pushnil(L);
              while (lua_next(L, -2) != 0) {
                const char *cat_label = lua_tostring(L, -1);
                if (is_dta) {
                  int32_t cat_code = (int32_t)lua_tointeger(L, -2);
                  readstat_label_int32_value(label_set, cat_code, cat_label);
                } else {
                  double cat_code = lua_tonumber(L, -2);
                  readstat_label_double_value(label_set, cat_code, cat_label);
                }
                lua_pop(L, 1);
              }
              int bind_v;
              for (bind_v = 0; bind_v < var_count; bind_v++) {
                if (strcmp(variable_categories[bind_v], dict_name) == 0 && variables_list[bind_v] != NULL) {
                  readstat_variable_set_label_set(variables_list[bind_v], label_set);
                }
              }
              memcpy(added_dicts[added_count++], dict_name, sizeof(added_dicts[0]));
            }
          }
          lua_pop(L, 1);
        }
      }
    }
  }
  lua_pop(L, 1);
  /* --- PHASE 3: CALCULATE ROWS COUNT AND BEGIN FILE GENERATION --- */
  lua_pushstring(L, "data");
  lua_gettable(L, 1);
  int row_count = 0;
  if (!lua_istable(L, -1)) {
    readstat_writer_free(writer);
    fclose(f);
    luaL_error(L, "Error in " LUA_QS ": input table is missing the " LUA_QS " field.", "readstat.write", "data");
    return 1;  /* prevent pointer ‘f’ may be used after ‘fclose’ warnings */
  } else {
    row_count = lua_rawlen(L, -1);
  }
  readstat_error_t error;
  if (is_dta) {
    readstat_writer_set_file_format_version(writer, dta_version);
    error = readstat_begin_writing_dta(writer, f, row_count);
  } else if (has_ext_ci(filename, ".sas7bdat")) {
    error = readstat_begin_writing_sas7bdat(writer, f, row_count);
  } else if (has_ext_ci(filename, ".xpt")) {
    readstat_writer_set_file_format_version(writer, 5);
    error = readstat_begin_writing_xport(writer, f, row_count);
  } else if (has_ext_ci(filename, ".por")) {
    error = readstat_begin_writing_por(writer, f, row_count);
  } else {
    readstat_writer_set_compression(writer, compression);
    error = readstat_begin_writing_sav(writer, f, row_count);
  }
  if (error == READSTAT_OK && row_count > 0) {
    /* --- PHASE 4: ITERATE ROWS AND WRITE CELL VALUES --- */
    int use_tagged_undef = is_dta ? 1 : (is_sas ? 2 : 0);
    int r;
    for (r = 1; r <= row_count; r++) {
      lua_rawgeti(L, -1, r);
      if (lua_istable(L, -1)) {
        readstat_begin_row(writer);
        int c;
        for (c = 1; c <= var_count; c++) {
          readstat_variable_t *variable = variables_list[c - 1];
          uint8_t kind = variable_kinds[c - 1];
          lua_rawgeti(L, -1, c);

          if (kind == 2) {
            readstat_variable_t *var_im = variables_im_list[c - 1];
            double re = 0.0, im = 0.0;
            int has_val = 0;
            if (!lua_isnil(L, -1)) {
              if (agn_iscomplex(L, -1)) {
                if (agn_getcmplxparts(L, -1, &re, &im)) {
                  has_val = 1;
                }
              } else {
                int exception = 0;
                lua_Number n = lua_isfail(L, -1) ? -1 :
                               (lua_isboolean(L, -1) ? lua_toboolean(L, -1) : agn_tonumberx(L, -1, &exception));
                if (!exception) {
                  re = (double)n;
                  im = 0.0;
                  has_val = 1;
                }
              }
            }
            if (has_val) {
              if (isnan(re)) insert_undefined_value(writer, variable, use_tagged_undef);
              else if (use_tagged_undef == 1 && re > 8.988465674311579e+307) readstat_insert_tagged_missing_value(writer, variable, 'i');
              else readstat_insert_double_value(writer, variable, re);

              if (var_im) {
                if (isnan(im)) insert_undefined_value(writer, var_im, use_tagged_undef);
                else if (use_tagged_undef == 1 && im > 8.988465674311579e+307) readstat_insert_tagged_missing_value(writer, var_im, 'i');
                else readstat_insert_double_value(writer, var_im, im);
              }
            } else {
              readstat_insert_missing_value(writer, variable);
              if (var_im) readstat_insert_missing_value(writer, var_im);
            }
          } else if (lua_isnil(L, -1)) {
            readstat_insert_missing_value(writer, variable);
          } else if (readstat_variable_get_type(variable) == READSTAT_TYPE_STRING) {
            const char *str = lua_tostring(L, -1);
            if (str == NULL) {
              readstat_insert_missing_value(writer, variable);
            } else {
              readstat_insert_string_value(writer, variable, str);
            }
          } else {
            int exception = 0;
            lua_Number n = lua_isfail(L, -1) ? -1 :
                           (lua_isboolean(L, -1) ? lua_toboolean(L, -1) : agn_tonumberx(L, -1, &exception));
            if (exception) {
              readstat_insert_missing_value(writer, variable);
            } else if (isnan((double)n)) {
              insert_undefined_value(writer, variable, use_tagged_undef);
            } else if (use_tagged_undef == 1 && (double)n > 8.988465674311579e+307) {
              readstat_insert_tagged_missing_value(writer, variable, 'i');
            } else {
              switch (readstat_variable_get_type(variable)) {
                case READSTAT_TYPE_INT8:
                  readstat_insert_int8_value(writer, variable, (int8_t)n);
                  break;
                case READSTAT_TYPE_INT16:
                  readstat_insert_int16_value(writer, variable, (int16_t)n);
                  break;
                case READSTAT_TYPE_INT32:
                  readstat_insert_int32_value(writer, variable, (int32_t)n);
                  break;
                case READSTAT_TYPE_FLOAT:
                  readstat_insert_float_value(writer, variable, (float)n);
                  break;
                default:
                  readstat_insert_double_value(writer, variable, (double)n);
                  break;
              }
            }
          }
          lua_pop(L, 1);
        }
        readstat_end_row(writer);
      }
      lua_pop(L, 1);
    }
  }
  lua_pop(L, 1);
  /* --- PHASE 5: CLEANUP & FLUSH METADATA --- */
  if (error == READSTAT_OK) {
    error = readstat_end_writing(writer);
  }
  readstat_writer_free(writer);
  fclose(f);
  if (error != READSTAT_OK) {
    luaL_error(L, "Error in " LUA_QS ": %s.", "readstat.write", readstat_error_message(error));
  } else {
    lua_pushboolean(L, 1);
  }
  return 1;
}


/* ********************************************************************************************* */
/* * The iterator, added 7.12.10, created by Gemini AI                                         * */
/* ********************************************************************************************* */

/* ********************************************************************************************* */
/* * Compact C-backed streaming iterator (low memory footprint for OS/2 & 32-bit platforms)    * */
/* ********************************************************************************************* */

enum {
  AGN_CELL_NIL = 0,
  AGN_CELL_NUM,
  AGN_CELL_INT,
  AGN_CELL_BOOL,
  AGN_CELL_FAIL,
  AGN_CELL_COMPLEX,
  AGN_CELL_STR
};

typedef struct {
  uint8_t kind;
  union {
    double d;
    lua_Integer i;
    struct { double re, im; } c;
    char *s;
  } u;
} agn_cell_t;

typedef struct {
  agn_cell_t *cells;
  size_t capacity;
  size_t max_cell;
  int col_count;
  int row_count;
  int current_row;
  int col_map[AGN_MAXFIELDS];
  uint8_t col_kind[AGN_MAXFIELDS];
  double pending_re;
  int has_pending_re;
} l_flat_ctx_t;

static void agn_free_iter_ctx (l_flat_ctx_t *ctx) {
  if (!ctx || !ctx->cells) return;
  size_t i;
  for (i = 0; i < ctx->max_cell; i++) {
    if (ctx->cells[i].kind == AGN_CELL_STR && ctx->cells[i].u.s) {
      free(ctx->cells[i].u.s);
      ctx->cells[i].u.s = NULL;
    }
  }
#ifdef __OS2__
  DosFreeMem(ctx->cells);
#else
  free(ctx->cells);
#endif
  ctx->cells = NULL;
  ctx->capacity = 0;
  ctx->max_cell = 0;
}

static int agn_iter_gc (lua_State *L) {
  l_flat_ctx_t *ctx = (l_flat_ctx_t *)lua_touserdata(L, 1);
  agn_free_iter_ctx(ctx);
  return 0;
}

static agn_cell_t *agn_ensure_cell (l_flat_ctx_t *ctx, size_t idx1) {
  if (idx1 == 0) return NULL;
  if (idx1 > ctx->capacity) {
    size_t new_cap = ctx->capacity ? ctx->capacity : 16384;
    while (new_cap < idx1) {
      new_cap = new_cap + (new_cap / 2); /* 1.5x growth instead of 2x */
    }
#ifdef __OS2__
    PVOID new_mem = NULL;
    ULONG alloc_bytes = (ULONG)(new_cap * sizeof(agn_cell_t));
    if (DosAllocMem(&new_mem, alloc_bytes, PAG_COMMIT | PAG_READ | PAG_WRITE | OBJ_ANY) != 0) {
      if (DosAllocMem(&new_mem, alloc_bytes, PAG_COMMIT | PAG_READ | PAG_WRITE) != 0) {
        return NULL;
      }
    }
    memset(new_mem, 0, alloc_bytes);
    if (ctx->cells) {
      memcpy(new_mem, ctx->cells, ctx->max_cell * sizeof(agn_cell_t));
      DosFreeMem(ctx->cells);
    }
    ctx->cells = (agn_cell_t *)new_mem;
#else
    agn_cell_t *nb = (agn_cell_t *)realloc(ctx->cells, new_cap * sizeof(agn_cell_t));
    if (!nb) return NULL;
    memset(nb + ctx->capacity, 0, (new_cap - ctx->capacity) * sizeof(agn_cell_t));
    ctx->cells = nb;
#endif
    ctx->capacity = new_cap;
  }
  if (idx1 > ctx->max_cell) {
    ctx->max_cell = idx1;
  }
  return &ctx->cells[idx1 - 1];
}

static int iter_handle_variable (int index, readstat_variable_t *variable,
                                 const char *val_labels, void *user_ctx) {
  (void)val_labels;
  l_flat_ctx_t *ctx = (l_flat_ctx_t *)user_ctx;
  if (index < 0 || index >= AGN_MAXFIELDS) {
    return READSTAT_HANDLER_OK;
  }
  const char *vlabel = readstat_variable_get_label(variable);
  int is_bool = check_and_strip_tag(vlabel, AGN_TAG_BOOL, NULL, 0);
  int is_cmplx_re = (!is_bool) && check_and_strip_tag(vlabel, AGN_TAG_COMPLEX_RE, NULL, 0);
  int is_cmplx_im = (!is_bool && !is_cmplx_re) && check_and_strip_tag(vlabel, AGN_TAG_COMPLEX_IM, NULL, 0);
  if (is_cmplx_im) {
    ctx->col_kind[index] = 3;
    ctx->col_map[index] = ctx->col_count;
    return READSTAT_HANDLER_OK;
  }
  ctx->col_count++;
  ctx->col_kind[index] = is_bool ? 1 : (is_cmplx_re ? 2 : 0);
  ctx->col_map[index] = ctx->col_count;
  return READSTAT_HANDLER_OK;
}

static int iter_handle_data (int row_index, readstat_variable_t *variable,
                             readstat_value_t value, void *user_ctx) {
  l_flat_ctx_t *ctx = (l_flat_ctx_t *)user_ctx;
  int var_index = readstat_variable_get_index(variable);
  if (row_index < 0 || var_index < 0 || var_index >= AGN_MAXFIELDS || ctx->col_count <= 0) {
    return READSTAT_HANDLER_OK;
  }
  int logical_col = ctx->col_map[var_index];
  uint8_t kind = ctx->col_kind[var_index];
  if (logical_col <= 0) return READSTAT_HANDLER_OK;
  size_t flat_idx = ((size_t)row_index * (size_t)ctx->col_count) + (size_t)logical_col;
  int is_undef = is_undefined_value(value, variable);
  int is_pos_inf = is_tagged_pos_inf(value);

  if (kind == 2) {
    if (is_undef) {
      ctx->pending_re = AGN_NAN;
      ctx->has_pending_re = 1;
    } else if (is_pos_inf) {
      ctx->pending_re = INFINITY;
      ctx->has_pending_re = 1;
    } else if (readstat_value_is_missing(value, variable)) {
      ctx->has_pending_re = 0;
    } else {
      ctx->pending_re = readstat_double_value(value);
      ctx->has_pending_re = 1;
    }
    return READSTAT_HANDLER_OK;
  }
  if (kind == 3) {
    if (!ctx->has_pending_re || (!is_undef && !is_pos_inf && readstat_value_is_missing(value, variable))) {
      ctx->has_pending_re = 0;
      return READSTAT_HANDLER_OK;
    }
    double im = is_undef ? AGN_NAN : (is_pos_inf ? INFINITY : readstat_double_value(value));
    agn_cell_t *cell = agn_ensure_cell(ctx, flat_idx);
    if (!cell) return READSTAT_HANDLER_ABORT;
    cell->kind = AGN_CELL_COMPLEX;
    cell->u.c.re = ctx->pending_re;
    cell->u.c.im = im;
    ctx->has_pending_re = 0;
    return READSTAT_HANDLER_OK;
  }
  if (is_undef) {
    agn_cell_t *cell = agn_ensure_cell(ctx, flat_idx);
    if (!cell) return READSTAT_HANDLER_ABORT;
    cell->kind = AGN_CELL_NUM;
    cell->u.d = AGN_NAN;
    return READSTAT_HANDLER_OK;
  }
  if (is_pos_inf) {
    agn_cell_t *cell = agn_ensure_cell(ctx, flat_idx);
    if (!cell) return READSTAT_HANDLER_ABORT;
    cell->kind = AGN_CELL_NUM;
    cell->u.d = INFINITY;
    return READSTAT_HANDLER_OK;
  }
  if (readstat_value_is_missing(value, variable)) {
    return READSTAT_HANDLER_OK;
  }
  readstat_type_t type = readstat_value_type(value);
  if (kind == 1) {
    int bval = 0;
    if (type == READSTAT_TYPE_DOUBLE || type == READSTAT_TYPE_FLOAT) {
      double d = readstat_double_value(value);
      bval = (d < 0.0) ? -1 : (d != 0.0);
    } else if (type == READSTAT_TYPE_INT32 || type == READSTAT_TYPE_INT16 || type == READSTAT_TYPE_INT8) {
      int32_t iv = readstat_int32_value(value);
      bval = (iv < 0) ? -1 : (iv != 0);
    } else {
      return READSTAT_HANDLER_OK;
    }
    agn_cell_t *cell = agn_ensure_cell(ctx, flat_idx);
    if (!cell) return READSTAT_HANDLER_ABORT;
    if (bval < 0) {
      cell->kind = AGN_CELL_FAIL;
    } else {
      cell->kind = AGN_CELL_BOOL;
      cell->u.i = bval;
    }
  } else if (type == READSTAT_TYPE_STRING || type == READSTAT_TYPE_STRING_REF) {
    const char *raw = readstat_string_value(value);
    const char *p = raw;
    while (p && (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n')) p++;
    if (!p || *p == '\0') {
      return READSTAT_HANDLER_OK;
    }
    agn_cell_t *cell = agn_ensure_cell(ctx, flat_idx);
    if (!cell) return READSTAT_HANDLER_ABORT;
    size_t slen = strlen(raw);
    char *copy = (char *)malloc(slen + 1);
    if (!copy) return READSTAT_HANDLER_ABORT;
    memcpy(copy, raw, slen + 1);
    cell->kind = AGN_CELL_STR;
    cell->u.s = copy;
  } else if (type == READSTAT_TYPE_DOUBLE || type == READSTAT_TYPE_FLOAT) {
    agn_cell_t *cell = agn_ensure_cell(ctx, flat_idx);
    if (!cell) return READSTAT_HANDLER_ABORT;
    cell->kind = AGN_CELL_NUM;
    cell->u.d = readstat_double_value(value);
  } else if (type == READSTAT_TYPE_INT32 || type == READSTAT_TYPE_INT16 || type == READSTAT_TYPE_INT8) {
    agn_cell_t *cell = agn_ensure_cell(ctx, flat_idx);
    if (!cell) return READSTAT_HANDLER_ABORT;
    cell->kind = AGN_CELL_INT;
    cell->u.i = (lua_Integer)readstat_int32_value(value);
  }
  return READSTAT_HANDLER_OK;
}

static int iter (lua_State *L) {
  l_flat_ctx_t *ctx = (l_flat_ctx_t *)lua_touserdata(L, lua_upvalueindex(1));
  if (!ctx || !ctx->cells || ctx->current_row >= ctx->row_count || ctx->col_count <= 0) {
    agn_free_iter_ctx(ctx);
    lua_pushnil(L);
    return 1;
  }
  int row = ctx->current_row++;
  int cols = ctx->col_count;
  lua_createtable(L, cols, 0);
  size_t base = (size_t)row * (size_t)cols;
  int c;
  for (c = 1; c <= cols; c++) {
    agn_cell_t *cell = &ctx->cells[base + (size_t)(c - 1)];
    switch (cell->kind) {
      case AGN_CELL_NUM:
        lua_pushnumber(L, cell->u.d);
        lua_rawseti(L, -2, c);
        break;
      case AGN_CELL_INT:
        lua_pushinteger(L, cell->u.i);
        lua_rawseti(L, -2, c);
        break;
      case AGN_CELL_BOOL:
        lua_pushboolean(L, (int)cell->u.i);
        lua_rawseti(L, -2, c);
        break;
      case AGN_CELL_FAIL:
        lua_pushfail(L);
        lua_rawseti(L, -2, c);
        break;
      case AGN_CELL_COMPLEX:
        agn_pushcomplex(L, cell->u.c.re, cell->u.c.im);
        lua_rawseti(L, -2, c);
        break;
      case AGN_CELL_STR:
        if (cell->u.s) {
          lua_pushstring(L, cell->u.s);
          lua_rawseti(L, -2, c);
          free(cell->u.s);
          cell->u.s = NULL;
        }
        break;
      default:
        break;
    }
    cell->kind = AGN_CELL_NIL;
  }
  if (ctx->current_row >= ctx->row_count) {
    agn_free_iter_ctx(ctx);
  }
  return 1;
}

static int readstat_iterate (lua_State *L) {
  const char *filename = luaL_checkstring(L, 1);
  if (!tools_exists(filename)) {
    luaL_error(L, "Error in " LUA_QS ": file does not exist or is inaccessible.", "readstat.iterate");
    return 0;
  }
  l_flat_ctx_t *ctx = (l_flat_ctx_t *)lua_newuserdata(L, sizeof(l_flat_ctx_t));
  memset(ctx, 0, sizeof(l_flat_ctx_t));
  lua_newtable(L);
  lua_pushcfunction(L, agn_iter_gc);
  lua_setfield(L, -2, "__gc");
  lua_setmetatable(L, -2);

  readstat_parser_t *parser = readstat_parser_init();
  if (!parser) {
    luaL_error(L, "Error in " LUA_QS ": failed to initialise parser.", "readstat.iterate");
    return 0;
  }
  readstat_set_variable_handler(parser, &iter_handle_variable);
  readstat_set_value_handler(parser, &iter_handle_data);
  readstat_error_t error;
#ifdef __OS2__
  FILE *io_fp = NULL;
  readstat_set_open_handler(parser, agn_rs_open);
  readstat_set_close_handler(parser, agn_rs_close);
  readstat_set_read_handler(parser, agn_rs_read);
  readstat_set_seek_handler(parser, agn_rs_seek);
  readstat_set_update_handler(parser, agn_rs_update);
  readstat_set_io_ctx(parser, &io_fp);
#endif
  if (is_dta_file(filename)) {
    error = readstat_parse_dta(parser, filename, ctx);
  } else if (has_ext_ci(filename, ".sas7bdat")) {
    error = readstat_parse_sas7bdat(parser, filename, ctx);
  } else if (has_ext_ci(filename, ".sas7bcat")) {
    error = readstat_parse_sas7bcat(parser, filename, ctx);
  } else if (has_ext_ci(filename, ".xpt")) {
    error = readstat_parse_xport(parser, filename, ctx);
  } else if (has_ext_ci(filename, ".por")) {
    error = readstat_parse_por(parser, filename, ctx);
  } else {
    error = readstat_parse_sav(parser, filename, ctx);
  }
  readstat_parser_free(parser);
  if (error != READSTAT_OK) {
    agn_free_iter_ctx(ctx);
    luaL_error(L, "Error in " LUA_QS ": got readstat error %s.", "readstat.iterate",
    readstat_error_message(error));
    return 0;
  }
  ctx->row_count = (ctx->col_count > 0) ? (int)(ctx->max_cell / (size_t)ctx->col_count) : 0;
  lua_pushcclosure(L, iter, 1);
  return 1;
}


/* Register the module functions for Lua 5.1 / Agena core */
static const struct luaL_Reg readstat_funcs[] = {
  {"iterate", readstat_iterate},
  {"load",    readstat_load},
  {"write",   readstat_write},
  {NULL,      NULL}
};

int luaopen_readstat(lua_State *L) {
  luaL_register(L, AGENA_READSTATLIBNAME, readstat_funcs);
  return 1;
}
