/*
 * This is what I fed Claude. I worked on isolating the NGINX config file and after a while I stopped here
 */



#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <stdarg.h>
#include <unistd.h>
#include <dirent.h>
#include <ifaddrs.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>

#define NGX_CONF_BUFFER  4096

#define ngx_file_size(sb)        (sb)->st_size
#define ngx_memmove(dst, src, n)  (void) memmove(dst, src, n)
#define LF     (u_char) '\n'
#define CR     (u_char) '\r'
#define ngx_cpymem(dst, src, n)   (((u_char *) memcpy(dst, src, n)) + (n))
#define ngx_memcpy(dst, src, n)   (void) memcpy(dst, src, n)

typedef intptr_t        ngx_int_t;
typedef uintptr_t       ngx_uint_t;
typedef intptr_t        ngx_flag_t;


typedef struct ngx_buf_s  ngx_buf_t;

typedef struct ngx_module_s          ngx_module_t;
typedef struct ngx_conf_s            ngx_conf_t;
typedef struct ngx_cycle_s           ngx_cycle_t;
typedef struct ngx_pool_s            ngx_pool_t;
typedef struct ngx_chain_s           ngx_chain_t;
typedef struct ngx_log_s             ngx_log_t;
typedef struct ngx_open_file_s       ngx_open_file_t;
typedef struct ngx_command_s         ngx_command_t;
typedef struct ngx_file_s            ngx_file_t;
typedef struct ngx_event_s           ngx_event_t;
typedef struct ngx_event_aio_s       ngx_event_aio_t;
typedef struct ngx_connection_s      ngx_connection_t;
typedef struct ngx_thread_task_s     ngx_thread_task_t;
typedef struct ngx_ssl_s             ngx_ssl_t;
typedef struct ngx_ssl_cache_s       ngx_ssl_cache_t;
typedef struct ngx_proxy_protocol_s  ngx_proxy_protocol_t;
typedef struct ngx_quic_stream_s     ngx_quic_stream_t;
typedef struct ngx_ssl_connection_s  ngx_ssl_connection_t;
typedef struct ngx_udp_connection_s  ngx_udp_connection_t;

typedef int                      ngx_fd_t;
typedef struct stat              ngx_file_info_t;

typedef struct {
    size_t      len;
    u_char     *data;
} ngx_str_t;

struct ngx_file_s {
    ngx_fd_t                   fd;
    ngx_str_t                  name;
    ngx_file_info_t            info;

    off_t                      offset;
    off_t                      sys_offset;

    ngx_log_t                 *log;

#if (NGX_THREADS || NGX_COMPAT)
    ngx_int_t                (*thread_handler)(ngx_thread_task_t *task,
                                               ngx_file_t *file);
    void                      *thread_ctx;
    ngx_thread_task_t         *thread_task;
#endif

#if (NGX_HAVE_FILE_AIO || NGX_COMPAT)
    ngx_event_aio_t           *aio;
#endif

    unsigned                   valid_info:1;
    unsigned                   directio:1;
};

typedef char *(*ngx_conf_handler_pt)(ngx_conf_t *cf,
    ngx_command_t *dummy, void *conf);

struct ngx_command_s {
    ngx_str_t             name;
    ngx_uint_t            type;
    char               *(*set)(ngx_conf_t *cf, ngx_command_t *cmd, void *conf);
    ngx_uint_t            conf;
    ngx_uint_t            offset;
    void                 *post;
};

typedef struct {
    ngx_file_t            file;
    ngx_buf_t            *buffer;
    ngx_buf_t            *dump;
    ngx_uint_t            line;
} ngx_conf_file_t;

typedef struct {
    void        *elts;
    ngx_uint_t   nelts;
    size_t       size;
    ngx_uint_t   nalloc;
    ngx_pool_t  *pool;
} ngx_array_t;

struct ngx_conf_s {
    char                 *name;
    ngx_array_t          *args;

    ngx_cycle_t          *cycle;
    ngx_pool_t           *pool;
    ngx_pool_t           *temp_pool;
    ngx_conf_file_t      *conf_file;
    ngx_log_t            *log;

    void                 *ctx;
    ngx_uint_t            module_type;
    ngx_uint_t            cmd_type;

    ngx_conf_handler_pt   handler;
    void                 *handler_conf;
};

typedef void *            ngx_buf_tag_t;
struct ngx_buf_s {
    u_char          *pos;
    u_char          *last;
    off_t            file_pos;
    off_t            file_last;

    u_char          *start;         // start of buffer
    u_char          *end;           // end of buffer
    ngx_buf_tag_t    tag;
    ngx_file_t      *file;
    ngx_buf_t       *shadow;


    // the buf's content could be changed
    unsigned         temporary:1;


     // the buf's content is in a memory cache or in a read only memory
     // and must not be changed

    unsigned         memory:1;

    // the buf's content is mmap()ed and must not be changed
    unsigned         mmap:1;

    unsigned         recycled:1;
    unsigned         in_file:1;
    unsigned         flush:1;
    unsigned         sync:1;
    unsigned         last_buf:1;
    unsigned         last_in_chain:1;

    unsigned         last_shadow:1;
    unsigned         temp_file:1;

    // STUB
    int   num;
};










ssize_t ngx_read_file(ngx_file_t *file, u_char *buf, size_t size, off_t offset)
{
    ssize_t  n;

//    ngx_log_debug4(NGX_LOG_DEBUG_CORE, file->log, 0, "read: %d, %p, %uz, %O", file->fd, buf, size, offset);

#if (NGX_HAVE_PREAD)

    n = pread(file->fd, buf, size, offset);

    if (n == -1) {
        ngx_log_error(NGX_LOG_CRIT, file->log, ngx_errno,
                      "pread() \"%s\" failed", file->name.data);
        return NGX_ERROR;
    }

#else

    if (file->sys_offset != offset) {
        if (lseek(file->fd, offset, SEEK_SET) == -1) {
//            ngx_log_error(NGX_LOG_CRIT, file->log, ngx_errno, "lseek() \"%s\" failed", file->name.data);
            return -1;
        }

        file->sys_offset = offset;
    }

    n = read(file->fd, buf, size);

    if (n == -1) {
//        ngx_log_error(NGX_LOG_CRIT, file->log, ngx_errno, "read() \"%s\" failed", file->name.data);
        return -1;
    }

    file->sys_offset += n;

#endif

    file->offset += n;

    return n;
}




void *
ngx_array_push(ngx_array_t *a)
{
    void        *elt, *new;
    size_t       size;
    ngx_pool_t  *p;

    if (a->nelts == a->nalloc) {

        // the array is full

        size = a->size * a->nalloc;

        p = a->pool;

        if ((u_char *) a->elts + size == p->d.last
            && p->d.last + a->size <= p->d.end)
        {
            
            // the array allocation is the last in the pool and there is space for new allocation
             

            p->d.last += a->size;
            a->nalloc++;

        } else {
            // allocate a new array

            new = ngx_palloc(p, 2 * size);
            if (new == NULL) {
                return NULL;
            }

            ngx_memcpy(new, a->elts, size);
            a->elts = new;
            a->nalloc *= 2;
        }
    }

    elt = (u_char *) a->elts + a->size * a->nelts;
    a->nelts++;

    return elt;
}

void *
ngx_pnalloc(ngx_pool_t *pool, size_t size)
{
#if !(NGX_DEBUG_PALLOC)
    if (size <= pool->max) {
        return ngx_palloc_small(pool, size, 0);
    }
#endif

    return ngx_palloc_large(pool, size);
}
*/


// main
static ngx_int_t ngx_conf_read_token(ngx_conf_t *cf)
{
  u_char      *start, ch, *src, *dst;
  off_t        file_size;
  size_t       len;
  ssize_t      n, size;
  ngx_uint_t   found, need_space, last_space, sharp_comment, variable;
  ngx_uint_t   quoted, s_quoted, d_quoted, start_line;
  ngx_str_t   *word;
  ngx_buf_t   *b, *dump;

  found = 0;
  need_space = 0;
  last_space = 1;
  sharp_comment = 0;
  variable = 0;
  quoted = 0;
  s_quoted = 0;
  d_quoted = 0;

  cf->args->nelts = 0;
  b = cf->conf_file->buffer;
  dump = cf->conf_file->dump;
  start = b->pos;
  start_line = cf->conf_file->line;

  file_size = ngx_file_size(&cf->conf_file->file.info);

  for ( ;; )
  {
    if (b->pos >= b->last)
    {
      if (cf->conf_file->file.offset >= file_size)
      {
        if (cf->args->nelts > 0 || !last_space)
        {
          if (cf->conf_file->file.fd == -1)
          {
            printf("unexpected end of parameter, " "expecting \";\"\n");
//            ngx_conf_log_error(NGX_LOG_EMERG, cf, 0, "unexpected end of parameter, " "expecting \";\"");
            return -1;
          }

          printf("unexpected end of file, " "expecting \";\" or \"}\"\n");
//          ngx_conf_log_error(NGX_LOG_EMERG, cf, 0, "unexpected end of file, " "expecting \";\" or \"}\"");
          return -1;
        }

        return 3;
      }

      len = b->pos - start;

      if (len == NGX_CONF_BUFFER)
      {
        cf->conf_file->line = start_line;

        if (d_quoted)
        {
          ch = '"';

        } 
        
        else if (s_quoted) ch = '\'';
        
        else
        {
          printf("too long parameter \"%*s...\" started\n", (size_t) 10, start);
//          ngx_conf_log_error(NGX_LOG_EMERG, cf, 0, "too long parameter \"%*s...\" started", (size_t) 10, start);
          return -1;
        }

        printf("too long parameter, probably " "missing terminating \"%c\" character\n", ch);
//        ngx_conf_log_error(NGX_LOG_EMERG, cf, 0, "too long parameter, probably " "missing terminating \"%c\" character", ch);
        return -1;
      }

      if (len) ngx_memmove(b->start, start, len);

      size = (ssize_t) (file_size - cf->conf_file->file.offset);

      if (size > b->end - (b->start + len)) size = b->end - (b->start + len);


      FIRST: // first one
      n = ngx_read_file(&cf->conf_file->file, b->start + len, size, cf->conf_file->file.offset);

      if (n == -1) return -1;

      if (n != size)
      {
        printf(" returned " "only %z bytes instead of %z\n", n, size);
//        ngx_conf_log_error(NGX_LOG_EMERG, cf, 0, ngx_read_file_n " returned " "only %z bytes instead of %z", n, size);
        return -1;
      }

      b->pos = b->start + len;
      b->last = b->pos + n;
      start = b->start;

      if (dump) dump->last = ngx_cpymem(dump->last, b->pos, size);
    }

    ch = *b->pos++;

    if (ch == LF)
    {
      cf->conf_file->line++;

      if (sharp_comment) sharp_comment = 0;
    }

    if (sharp_comment) continue;

    if (quoted)
    {
      quoted = 0;
      continue;
    }

    if (need_space)
    {
      if (ch == ' ' || ch == '\t' || ch == CR || ch == LF)
      {
        last_space = 1;
        need_space = 0;
       continue;
      }

      if (ch == ';') return 0;

      if (ch == '{') return 1;

      if (ch == ')')
      {
        last_space = 1;
        need_space = 0;
      }
      else
      {
        printf("unexpected \"%c\"\n", ch);
//        ngx_conf_log_error(NGX_LOG_EMERG, cf, 0, "unexpected \"%c\"", ch);
        return -1;
      }
    }

    if (last_space)
    {
      start = b->pos - 1;
      start_line = cf->conf_file->line;

      if (ch == ' ' || ch == '\t' || ch == CR || ch == LF) continue;

      switch (ch)
      {
        case ';':
        case '{':
          if (cf->args->nelts == 0)
          {
            printf("unexpected \"%c\"\n", ch);
//            ngx_conf_log_error(NGX_LOG_EMERG, cf, 0, "unexpected \"%c\"", ch);
            return -1;
          }

          if (ch == '{') return 1;

          return 0;

        case '}':
          if (cf->args->nelts != 0)
          {
            printf("unexpected \"}\"\n");
//            ngx_conf_log_error(NGX_LOG_EMERG, cf, 0, "unexpected \"}\"");
            return -1;
          }

          return 2;

        case '#':
          sharp_comment = 1;
          continue;

        case '\\':
          quoted = 1;
          last_space = 0;
          continue;

        case '"':
          start++;
          d_quoted = 1;
          last_space = 0;
          continue;

        case '\'':
          start++;
          s_quoted = 1;
          last_space = 0;
          continue;

        case '$':
          variable = 1;
          last_space = 0;
          continue;

        default:
          last_space = 0;
      }

    } 
    
    else
    {
      if (ch == '{' && variable) continue;

      variable = 0;

      if (ch == '\\')
      {
        quoted = 1;
        continue;
      }

      if (ch == '$')
      {
        variable = 1;
        continue;
      }

      if (d_quoted)
      {
        if (ch == '"')
        {
          d_quoted = 0;
          need_space = 1;
          found = 1;
        }

      } 
      
      else if (s_quoted)
      {
        if (ch == '\'')
        {
          s_quoted = 0;
          need_space = 1;
          found = 1;
        }

      }
      
      else if (ch == ' ' || ch == '\t' || ch == CR || ch == LF || ch == ';' || ch == '{')
      {
        last_space = 1;
        found = 1;
      }

      if (found)
      {
        TODO: //these two idk how to fix
        word = ngx_array_push(cf->args);
        if (word == NULL) return -1;

        TODO2: // fix this
        word->data = ngx_pnalloc(cf->pool, b->pos - 1 - start + 1);
        if (word->data == NULL) return -1;

        for (dst = word->data, src = start, len = 0; src < b->pos - 1; len++)
        {
          if (*src == '\\')
          {
            switch (src[1])
            {
              case '"':
              case '\'':
              case '\\':
                src++;
                break;

              case 't':
                *dst++ = '\t';
                src += 2;
                continue;

              case 'r':
                *dst++ = '\r';
                src += 2;
                continue;

              case 'n':
                *dst++ = '\n';
                src += 2;
                continue;
            }

          }
          *dst++ = *src++;
        }
        
        *dst = '\0';
        word->len = len;

        if (ch == ';') return NULL;

        if (ch == '{') return 1;

        found = 0;
      }
    }
  }
}