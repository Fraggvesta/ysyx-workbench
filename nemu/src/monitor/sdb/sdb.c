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

#include <isa.h>
#include <memory/vaddr.h>
#include <cpu/cpu.h>
#include <readline/readline.h>
#include <readline/history.h>
#include "sdb.h"

static int is_batch_mode = false;

void init_regex();
void init_wp_pool();

/* We use the `readline' library to provide more flexibility to read from stdin. */
static char* rl_gets() {
  static char *line_read = NULL;

  if (line_read) {
    free(line_read);
    line_read = NULL;
  }

  line_read = readline("(nemu) ");

  if (line_read && *line_read) {
    add_history(line_read);
  }

  return line_read;
}

static int cmd_c(char *args) {
  cpu_exec(-1);
  return 0;
}


static int cmd_q(char *args) {
  nemu_state.state = NEMU_QUIT;
  return -1;
}

static int cmd_help(char *args);

static int cmd_si(char *args) {
  char *arg = strtok(NULL, " ");
  int i;
  if (arg == NULL) {
    cpu_exec(1);
    return 0;
  }
  else {
    if (sscanf(arg, "%d", &i) != 1) {
      printf("Invalid argument\n");
      return 0;
    }

    cpu_exec(i);
    return 0;
  }
}

static int cmd_info(char *args) {
  char *arg = strtok(NULL, " ");
  if (arg == NULL) {
    printf("Invalid argument\n");
    return 0;
  }

  if (strcmp(arg, "r") == 0) {
    isa_reg_display();
  }
	else if(strcmp(arg, "w") == 0) {
		wp_info();
	}
  else{
    printf("Invalid argument\n");
  }

  return 0;
}


static int cmd_x(char *args) {
  char *arg = strtok(NULL, " ");
  if (arg == NULL) {
    printf("Invalid argument\n");
    return 0;   
  }

  int i;
  if (sscanf(arg, "%d", &i) != 1) {
    printf("Invalid argument\n");
    return 0;
  }

  arg = strtok(NULL, " ");
  
  if (arg == NULL) {
    printf("Invalid argument\n");
    return 0;
  }


  uint32_t mem_addr;
  if (sscanf(arg, "%x", &mem_addr) != 1) {
    printf("Invalid argument\n");
    return 0;
  }

  for(int j = 0; j<i; j++){
    uint32_t addr = mem_addr + (j * 4);
    printf("0x%08x: 0x%08x\n", addr, vaddr_read(addr, 4));
  }
  return 0; 
}

static int cmd_p (char *args) {
  bool success = true;
  word_t result = expr(args, &success);
  if (success == false) {
    printf("Invalid expression\n");
    return 0;
  }
  
  printf("%d\n", result);
  return 0;
}

static int cmd_w (char *args) {
	activate_wp(args);
	return 0;
}

static int cmd_d (char *args) {
	char* arg = strtok(NULL, " ");
	if(arg == NULL) {
		printf("Invalid argument\n");	 
		return 0;
	}

	int NO;
	if(sscanf(arg, "%d", &NO) != 1) {
		printf("Invalid argument\n");
		return 0;
	}

	if (!delete_wp(NO)) {
		printf("There is no active watchpoint with №%d\n", NO);
	}
	
	return 0;
}

static struct {
  const char *name;
  const char *description;
  int (*handler) (char *);
} cmd_table [] = {
  { "help", "Display information about all supported commands", cmd_help },
  { "c", "Continue the execution of the program", cmd_c },
  { "q", "Exit NEMU", cmd_q },
  { "si", "Lets the program pause after executing N instructions using single step execution, When N is not given, the default is 1", cmd_si},
  { "info", " Print register status or print watchpoint information", cmd_info},
  { "x", "Finds the value of the expression EXPR, uses the result as the starting memory address, and outputs consecutive N 4 bytes in hexadecimal.", cmd_x},
  { "p", "Expression evaluation", cmd_p},
	{ "w", "set watchpoint", cmd_w},
	{ "d", "delete a watchpoint", cmd_d },
  /* TODO: Add more commands */
};

#define NR_CMD ARRLEN(cmd_table)

static int cmd_help(char *args) {
  /* extract the first argument */
  char *arg = strtok(NULL, " ");
  int i;

  if (arg == NULL) {
    /* no argument given */
    for (i = 0; i < NR_CMD; i ++) {
      printf("%s - %s\n", cmd_table[i].name, cmd_table[i].description);
    }
  }
  else {
    for (i = 0; i < NR_CMD; i ++) {
      if (strcmp(arg, cmd_table[i].name) == 0) {
        printf("%s - %s\n", cmd_table[i].name, cmd_table[i].description);
        return 0;
      }
    }
    printf("Unknown command '%s'\n", arg);
  }
  return 0;
}


void sdb_set_batch_mode() {
  is_batch_mode = true;
}

void sdb_mainloop() {
  if (is_batch_mode) {
    cmd_c(NULL);
    return;
  }

  for (char *str; (str = rl_gets()) != NULL; ) {
    char *str_end = str + strlen(str);

    /* extract the first token as the command */
    char *cmd = strtok(str, " ");
    if (cmd == NULL) { continue; }

    /* treat the remaining string as the arguments,
     * which may need further parsing
     */
    char *args = cmd + strlen(cmd) + 1;
    if (args >= str_end) {
      args = NULL;
    }

#ifdef CONFIG_DEVICE
    extern void sdl_clear_event_queue();
    sdl_clear_event_queue();
#endif

    int i;
    for (i = 0; i < NR_CMD; i ++) {
      if (strcmp(cmd, cmd_table[i].name) == 0) {
        if (cmd_table[i].handler(args) < 0) { return; }
        break;
      }

    }

    if (i == NR_CMD) { printf("Unknown command '%s'\n", cmd); }
  }
}

void init_sdb() {
  /* Compile the regular expressions. */
  init_regex();

  /* Initialize the watchpoint pool. */
  init_wp_pool();
}
