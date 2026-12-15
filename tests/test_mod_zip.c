#include "steam_install.h"
#include <stdio.h>
/* Usage: sg_mod_zip_probe ROOT  (ROOT/mods_in holds the zips) -> prints MOD_ZIP installed=N */
int main(int argc,char **argv){
 if(argc<2)return 2;
 int n=sg_steam_install_mod_zips(argv[1],stdout);
 printf("MOD_ZIP installed=%d\n",n);return 0;
}
