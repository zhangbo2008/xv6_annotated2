#include "types.h"
#include "stat.h"
#include "user.h"

int
main(int argc, char *argv[])
{
  int i;

  for(i = 1; i < argc; i++)
    printf(1, "%s%s", argv[i], i+1 < argc ? " " : "\n");//如果不是最后一个那么就多打印空格, 如果最后一个就多打印一个换行符
  exit();
}
