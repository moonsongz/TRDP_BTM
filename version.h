/* Author: Heemoon */
#ifndef __VER_H__
#define __VER_H__
 
#define VER_MAJOR              
#define VER_MINOR              
#define VER_PATCH              
 
#define COMPILE_DATE           2511131806
 
#define VER_STR(A, B, C)      #A "." #B "." #C
#define VER_PRE_STR(major, minor, patch) "#major#.#minor#.#patch#"
#define VER_STRING VER_PRE_STR(, , )
#endif
