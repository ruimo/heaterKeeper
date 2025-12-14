#!/bin/sh -xe
lcov --capture --directory . --output-file coverage.info
genhtml coverage.info --output-directory html
open html/index.html
