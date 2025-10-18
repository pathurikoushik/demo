#!/bin/bash

# This script generates C++ code from the protocol buffer definitions.

PROTOC=protoc
PROTO_FILES=("./proto/messages.proto")
OUT_DIR="./include/proto"

mkdir -p $OUT_DIR
$PROTOC --cpp_out=$OUT_DIR "${PROTO_FILES[@]}"