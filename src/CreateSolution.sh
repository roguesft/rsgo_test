#!/bin/bash

pushd `dirname $0`
devtools/bin/vpc_linux /define:SKELETON +game /linux64 /mksln rlgo_partner /f
popd
