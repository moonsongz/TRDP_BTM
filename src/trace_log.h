/**

_////_//////        _//            _/       _// _//
     _//            _//           _/ //     _/    _//
     _//            _//          _/  _//    _/     _//
     _//    _/////  _//         _//   _//   _/// _/
     _//            _//        _////// _//  _/     _//
     _//            _//       _//       _// _/      _/
     _//            _////////_//         _//_//// _//


    * @author prome
    * @date 2025-01-08
    * @copyright
    * Copyright (c) 2025 t-lab
    *
    * history
    * 2025-01-08 : prome : first release

**/

#ifndef __TRACE_LOG_H__
#define __TRACE_LOG_H__

#define DEBUG_V1 1 // 디버그 켜기
#undef DEBUG_V1 // 디버그 끄기
//#define DEBUG_V2 1 // 디버그 켜기#undef DEBUG_V2 // 디버그 끄기

#ifdef DEBUG_V2
  #define DBG_V2(x)  putchar(x);fflush(stdout)   /* 디버그 켜면 출력 */
#else
  #define DBG_V2(x)  ((void)0)    /* 디버그 끄면 아예 사라짐 */
#endif
#ifdef DEBUG_V1
  #define DBG_V1(x)  putchar(x);fflush(stdout)   /* 디버그 켜면 출력 */
#else
  #define DBG_V1(x)  ((void)0)    /* 디버그 끄면 아예 사라짐 */
#endif



#define MAX_PRNT_STR_SIZE   256u         /**< Max. size of the debug/error string of debug function */
#define MAX_FRMT_SIZE       64u          /**< Max. size of the 'format' part */
#define MAX_ERR_STR_SIZE    (MAX_PRNT_STR_SIZE - MAX_FRMT_SIZE) /**< Max. size of the error part */


#define TMC_RESET  "\033[0m"
#define TMC_RED    "\033[31m"             /* Red */
#define TMC_GREEN  "\033[32m"             /* Green */
#define TMC_YELLOW "\033[33m"             /* Yellow */
#define TMC_BLUE   "\033[34m"             /* Blue */
#define TMC_CYAN   "\033[36m"             /* Cyan */

#include <string.h>
#include <stdio.h>
#include <stdint.h>
#include <time.h>
#include <sys/time.h>
#include <sys/types.h>
#include <unistd.h>
#include <syslog.h>
// #define USE_SYSLOG

// remove path
//#define __FILENAME__ (strrchr(__FILE__,'/')+1)  --error by fixed by R.
#ifndef __FILENAME__
static inline const char* __trace_basename__(const char *p) {
    const char *s = strrchr(p, '/');
    return s ? (s + 1) : p;
}
#define __FILENAME__ (__trace_basename__(__FILE__))
#endif

#ifndef USE_SYSLOG

#include <time.h>

#define TRACE(format, args...)							                    \
	{\
  char str[MAX_PRNT_STR_SIZE];						                      \
  char t[MAX_PRNT_STR_SIZE];                                    \
  \
  time_t now = time(NULL);                                      \
  struct tm *tm_info = localtime(&now);                         \
  struct timespec ts;                                           \
  \
  clock_gettime(CLOCK_REALTIME, &ts);                           \
  int milliseconds = ts.tv_nsec / 1000000;                      \
  char ms_str[8];                                               \
  snprintf(ms_str, sizeof(ms_str), ".%03d", milliseconds);      \
  strftime(t, sizeof(t), "%Y-%m-%d %H:%M:%S", tm_info);         \
  \
	(void)snprintf(str, sizeof(str), format, ## args);	          \
  printf("%s%s %-80s (%s:%d)\n",t,ms_str,str,__FILENAME__,__LINE__);             \
	}

#define TRACE_INFO(format, args...)							                    \
	{\
  char str[MAX_PRNT_STR_SIZE];						                      \
  char t[MAX_PRNT_STR_SIZE];                                    \
  \
  time_t now = time(NULL);                                      \
  struct tm *tm_info = localtime(&now);                         \
  struct timespec ts;                                           \
  \
  clock_gettime(CLOCK_REALTIME, &ts);                           \
  int milliseconds = ts.tv_nsec / 1000000;                      \
  char ms_str[8];                                               \
  snprintf(ms_str, sizeof(ms_str), ".%03d", milliseconds);      \
  strftime(t, sizeof(t), "%Y-%m-%d %H:%M:%S", tm_info);         \
  \
	(void)snprintf(str, sizeof(str), format, ## args);	          \
  printf("%s%s ",t,ms_str);            \
  printf(TMC_GREEN);            \
  printf("%-80s",str);             \
  printf(TMC_RESET);            \
  printf(" (%s:%d)\n",__FILENAME__,__LINE__);             \
	}

#define TRACE_WARN(format, args...)							                    \
	{\
  char str[MAX_PRNT_STR_SIZE];						                      \
  char t[MAX_PRNT_STR_SIZE];                                    \
  \
  time_t now = time(NULL);                                      \
  struct tm *tm_info = localtime(&now);                         \
  struct timespec ts;                                           \
  \
  clock_gettime(CLOCK_REALTIME, &ts);                           \
  int milliseconds = ts.tv_nsec / 1000000;                      \
  char ms_str[8];                                               \
  snprintf(ms_str, sizeof(ms_str), ".%03d", milliseconds);      \
  strftime(t, sizeof(t), "%Y-%m-%d %H:%M:%S", tm_info);         \
  \
	(void)snprintf(str, sizeof(str), format, ## args);	          \
  printf("%s%s ",t,ms_str);            \
  printf(TMC_YELLOW);            \
  printf("%-80s",str);             \
  printf(TMC_RESET);            \
  printf(" (%s:%d)\n",__FILENAME__,__LINE__);             \
	}


#define TRACE_ERR(format, args...)							                \
	{\
  char str[MAX_PRNT_STR_SIZE];						                      \
  char t[MAX_PRNT_STR_SIZE];                                    \
  \
  time_t now = time(NULL);                                      \
  struct tm *tm_info = localtime(&now);                         \
  struct timespec ts;                                           \
  \
  clock_gettime(CLOCK_REALTIME, &ts);                           \
  int milliseconds = ts.tv_nsec / 1000000;                      \
  char ms_str[8];                                               \
  snprintf(ms_str, sizeof(ms_str), ".%03d", milliseconds);      \
  strftime(t, sizeof(t), "%Y-%m-%d %H:%M:%S", tm_info);         \
  \
	(void)snprintf(str, sizeof(str), format, ## args);	          \
  printf("%s%s ",t,ms_str);            \
  printf(TMC_RED);            \
  printf("%-80s",str);             \
  printf(TMC_RESET);            \
  printf(" (%s:%d)\n",__FILENAME__,__LINE__);             \
	}


// #define TRACE_OK(format, args...)							                    \
// 	{char str[MAX_PRNT_STR_SIZE];						                        \
// 	(void)snprintf(str, sizeof(str), format, ## args);	            \
// 	printf("[%20s:%4d]",__FILENAME__,__LINE__);            \
//   printf(TMC_GREEN);            \
//   printf(" %s\n",str);            \
//   printf(TMC_RESET);            \
// 	}


// #define TRACE_ERR(format, args...)							                  \
// 	{char str[MAX_PRNT_STR_SIZE];						                        \
// 	(void)snprintf(str, sizeof(str), format, ## args);	            \
// 	printf("[%20s:%4d]",__FILENAME__,__LINE__);            \
//   printf(TMC_RED);            \
//   printf(" %s\n",str);            \
//   printf(TMC_RESET);            \
// 	}


// #define TRACE_INFO(format, args...)							                  \
// 	{char str[MAX_PRNT_STR_SIZE];						                        \
// 	(void)snprintf(str, sizeof(str), format, ## args);	            \
// 	printf("[%20s:%4d]",__FILENAME__,__LINE__);            \
//   printf(TMC_CYAN);            \
//   printf(" %s\n",str);            \
//   printf(TMC_RESET);            \
// 	}


#else

#define TRACE(format, args...)                                \
	{char str[MAX_PRNT_STR_SIZE];                               \
	(void)snprintf(str,sizeof(str), format, ## args);           \
	syslog(LOG_INFO,"%-80s \t(%s:%d)",str,__FILENAME__,__LINE__); \
  }


#define TRACE_OK(format, args...)                             \
	{char str[MAX_PRNT_STR_SIZE];                               \
	(void)snprintf(str,sizeof(str), format, ## args);           \
	syslog(LOG_INFO,"%-80s \t(%s:%d) ",str,__FILENAME__,__LINE__); \
  }


#define TRACE_ERR(format, args...)                            \
	{char str[MAX_PRNT_STR_SIZE];                               \
	(void)snprintf(str,sizeof(str), format, ## args);           \
	syslog(LOG_ERR ,"%-80s \t(%s:%d)",str,__FILENAME__,__LINE__); \
  }


#define TRACE_INFO(format, args...)                            \
	{char str[MAX_PRNT_STR_SIZE];                                \
	(void)snprintf(str,sizeof(str), format, ## args);            \
	syslog(LOG_INFO ,"%-80s \t(%s:%d)",str,__FILENAME__,__LINE__); \
  }


#endif



/************************************************************/
/*   Console Color Define                                   */
/************************************************************/
#define RESET "\033[0m"
#define BLACK "\033[30m"			  /* Black */
#define DARKGRAY "\033[90m"			  /* Black */
#define LIGHTGRAY "\033[37m"		  /* Black */
#define RED "\033[31m"				  /* Red */
#define GREEN "\033[32m"			  /* Green */
#define YELLOW "\033[33m"			  /* Yellow */
#define BLUE "\033[34m"				  /* Blue */
#define REDB "\033[41m"				  /* Red */
#define GREENB "\033[42m"			  /* Green */
#define YELLOWB "\033[43m"			  /* Yellow */
#define BLUEB "\033[44m"			  /* Blue */
#define MAGENTA "\033[35m"			  /* Magenta */
#define CYAN "\033[36m"				  /* Cyan */
#define WHITE "\033[37m"			  /* White */
#define BOLDBLACK "\033[1m\033[30m"	  /* Bold Black */
#define BOLDRED "\033[1m\033[31m"	  /* Bold Red */
#define BOLDGREEN "\033[1m\033[32m"	  /* Bold Green */
#define BOLDYELLOW "\033[1m\033[33m"  /* Bold Yellow */
#define BOLDBLUE "\033[1m\033[34m"	  /* Bold Blue */
#define BOLDMAGENTA "\033[1m\033[35m" /* Bold Magenta */
#define BOLDCYAN "\033[1m\033[36m"	  /* Bold Cyan */
#define BOLDWHITE "\033[1m\033[37m"	  /* Bold White */

#define SET_VT_RESET() printf(RESET)
#define SET_VT_RED() printf(RED)
#define SET_VT_GREEN() printf(GREEN)
#define SET_VT_BLUE() printf(BLUE)
#define SET_VT_GREEN() printf(GREEN)
#define SET_VT_YELLOW() printf(YELLOW)
#define SET_VT_MAGENTA() printf(MAGENTA)
#define SET_VT_CYAN() printf(CYAN)
#define SET_VT_WHITE() printf(WHITE)

/************************************************************/
/*   Console Cuser Set Define                               */
/************************************************************/
#define CLEAR_VT_SCREEN() printf("\033[2J");
#define GOTO_VT_XY(x, y) printf("\033[%d;%dH", y, x);
#define CURSOR_VT_UP(y) printf("\033[%dA", y);
#define CURSOR_VT_DOWN(y) printf("\033[%dB", y);
#define CURSOR_VT_RIGHT(x) printf("\033[%dC", x);
#define CURSOR_VT_LEFT(x) printf("\033[%dD", x);
#define LINE_VT_CLEAR printf("\033[K\r");


void msg16_dump(const char *desc, void *addr, int len);
void msg_dump(const char *desc, void *addr, int len);

#endif // __TRACE_LOG_H__