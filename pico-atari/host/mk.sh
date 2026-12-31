cd "$(dirname "$0")/.."; gcc -DHOST_DEBUG -O2 -g -Wall -Wno-parentheses -Wno-unused -o host/$1 host/host.c $1/*.c core/*.c -lm 2>&1 | grep -E "error|warning" | head -20
