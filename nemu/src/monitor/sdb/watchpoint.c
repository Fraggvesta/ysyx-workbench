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

#include "sdb.h"

#define NR_WP 32

typedef struct watchpoint {
	int NO;
	struct watchpoint *next;
	char expr[65536];
	word_t last_result;
	/* TODO: Add more members if necessary */
} WP;

static WP wp_pool[NR_WP] = {};
static WP *head = NULL, *free_ = NULL;

void init_wp_pool() {
	int i;
	for (i = 0; i < NR_WP; i ++) {
		wp_pool[i].NO = i;
		wp_pool[i].next = (i == NR_WP - 1 ? NULL : &wp_pool[i + 1]);
	}

	head = NULL;
	free_ = wp_pool;
}

/* TODO: Implement the functionality of watchpoint */

WP* new_wp() {
	if (free_ == NULL) {
		assert(0);
	}

	WP* temp = free_;
	free_ = free_->next;
	temp->next = head;
	head = temp;
	return head;	
}

void free_wp(WP *wp) {
	if(head == NULL){
		printf("There are no active watchpoints\n");
	}

	if (wp == head) {
		head = wp->next;
	}
	else {
		WP* prev = head;
		while (prev->next != wp) {
			prev = prev->next;

			if(prev == NULL) {
				assert(0);
			}

		}

		prev->next = wp->next;
	}

	wp->next = free_;
	free_ = wp;
}

bool check_wp() {
	WP* i = head;
	bool status = false;
	bool success = true;
	while (i != NULL) {
		word_t result = expr(i->expr, &success);
		if (success == false) {
			printf("Watchpoint %d was triggered but new expr is invalid\n", i->NO);
			assert(0);
		}

		if(result != i->last_result) {
			printf("Watchpoint %d: %s\n", i->NO, i->expr);
			printf("Old value = " FMT_WORD "\n", i->last_result);
			printf("New value = " FMT_WORD "\n", result);
			i->last_result = result;
			status = true;
		}
		i = i->next;
	}

	return status;
}

void wp_info() {
	WP* i = head;
	printf("%-8s%s\n", "Num", "What");
	while (i != NULL) {
		printf("%-8d%s\n", i->NO, i->expr);
		i = i->next;
	}
}

bool delete_wp(int NO) {
	if(head == NULL) {
		printf("There is no active watchpoints, see \"info w\"\n");
		return false;
	}
	
	WP* i = head;
	while(i->NO != NO) {
		if (i == NULL) {
			return false;
		}

		i = i->next;
	}

	free_wp(i);
	return true;
}

void activate_wp (char *expr_) {
	bool success = true;
	word_t result = expr(expr_, &success);
	if (success == false) {
		printf("Invalid expression\n");
		return;
	}

	WP* new = new_wp();
	new->last_result = result;
	strcpy(new->expr, expr_);
}
