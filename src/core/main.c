#include "../spyderfly.h"

int main(int argc, char *argv[])
{
  if (argc < 2)
  {
    printf("\nPlease enter a sub command. Run \"sudo spyderfly -h\" to see sub-commands\n\n");
    return 0;
  }

  if (strcmp(argv[1], "--auto-config") == 0)
  {
    auto_config();
    return 0;
  }

  else if (strcmp(argv[1], "-h") == 0)
  {
    printf(
      "\nSpyderFly commands:\n\n"
      
      "  --auto-config    auto config for sites\n"
      "\n"
      "  -h    lists commands\n"
      "  -s    start SpyderFly\n"
      "  -t    test current config\n"
      "  -r    reload sites\n"
      "  -v    version\n"
      "\n"
    );
    return 0;
  }

  else if (strcmp(argv[1], "-s") == 0) start_spyderfly();

  else if (strcmp(argv[1], "-t") == 0)
  {
    printf("Testing not setup yet\n");
    return 0;
  }

  else if (strcmp(argv[1], "-r") == 0)
  {
    printf("Reloading not setup yet\n");
    return 0;
  }

  else if (strcmp(argv[1], "-v") == 0)
  {
    printf("SpyderFly v%s\n"
      "Copyright (c) SizableSplash\n"
      "Visit https://spyderfly.sizablesplash.com for releases and support\n"
      "Thank you for choosing SpyderFly!\n",
      SPYDRFLY_CURR_VERS
    );
    return 0;
  }

  else if (strcmp(argv[1], "-jv") == 0) printf(SPYDRFLY_CURR_VERS);

  else printf("Error! '%s' not valid sub-command\n", argv[1]);
}