/***************************************************************************************
* Copyright (c) 2014-2024 Zihao Yu, Nanjing University
*
* NEMU is licensed under Mulan PSL v2.
* You can use this software according to the terms and conditions of the Mulan PSL v2.
* You may obtain a copy of Mulan PSL v2 at:
*          http://license.coscl.org.cn/MulanPSL2
*
* THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
* EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
* MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
*
* See the Mulan PSL v2 for more details.
***************************************************************************************/

#include <common.h>

void init_monitor(int, char *[]);
void am_init_monitor();
void engine_start();
int is_exit_status_bad();
word_t expr(char* e, bool *success);

int main(int argc, char *argv[]) {
  /* Initialize the monitor. */
#ifdef CONFIG_TARGET_AM
  am_init_monitor();
#else
  init_monitor(argc, argv);
#endif

	FILE *fp = fopen("tools/gen-expr/build/input", "r");
	
	if (fp == NULL) {
		printf("Couldn't open the input file\n");
		return 1;
	}
	
	char buf[65536];
	bool flag = true;
	while (fgets(buf, 65536, fp)) {
		char result[11];
		bool success;
		sscanf(buf, "%s", result);
		buf[strlen(buf) - 1] = '\0';
		word_t result_sdb = expr(buf + strlen(result) + 1, &success);
		if (success != true) {
			printf("expr() function error: success = false\n");
			flag = false;
		}

		if (result_sdb != strtoull(result, NULL, 10)) {
			printf("Results don't match :(\n");
			flag = false;
		}
	}
	fclose(fp);
	if (flag) {
		printf("Tests have been passed \n");
	}
	else {printf("Tests have been failed\n");}

  /* Start engine. */
  engine_start();

  return is_exit_status_bad();
}
