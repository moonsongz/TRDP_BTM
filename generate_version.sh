#!/bin/bash

BUILD_DATE=($(date "+%y%m%d%H%M"))
AUTHOR=($(git config --list | awk '/user.name'/ | cut -d "=" -f2))

VER_MAJOR=($(git tag | cut -d'.' -f1))
VER_MINOR=($(git tag | cut -d'.' -f2))
VER_PATCH=($(git rev-list --all --count))

VER_HEADER_FILE=$1/version.h

echo	"/* Author: ${AUTHOR} */"	> ${VER_HEADER_FILE}
echo 	"#ifndef __VER_H__"    >> ${VER_HEADER_FILE}
echo 	"#define __VER_H__"    >> ${VER_HEADER_FILE}
echo    " "    >> ${VER_HEADER_FILE}
echo	"#define VER_MAJOR              ${VER_MAJOR}"	>> ${VER_HEADER_FILE}
echo	"#define VER_MINOR              ${VER_MINOR}"	>> ${VER_HEADER_FILE}
echo	"#define VER_PATCH              ${VER_PATCH}"   >> ${VER_HEADER_FILE}
echo    " "    >> ${VER_HEADER_FILE}
echo	"#define COMPILE_DATE           ${BUILD_DATE}"	>> ${VER_HEADER_FILE}
echo    " "    >> ${VER_HEADER_FILE}
echo    "#define VER_STR(A, B, C)      #A \".\" #B \".\" #C"	>> ${VER_HEADER_FILE}
echo	"#define VER_PRE_STR(major, minor, patch) \"#major#.#minor#.#patch#\"" >> ${VER_HEADER_FILE}
echo	"#define VER_STRING VER_PRE_STR(${VER_MAJOR}, ${VER_MINOR}, ${VER_PATCH})" >> ${VER_HEADER_FILE}
echo	"#endif" >> ${VER_HEADER_FILE}