#!/bin/bash -exu
find . -name  conanbuild.sh
pwd
echo Sourcing:
ls -lrth build/*/generators/conanbuild.sh
source build/*/generators/conanbuild.sh
protoc "--proto_path=${1}" "--cpp_out=${2}" "${3}"
