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

/* We use the POSIX regex functions to process regular expressions.
 * Type 'man regex' for more information about POSIX regex functions.
 */
#include <regex.h>
#include <memory/vaddr.h>

enum {
  TK_NOTYPE = 256, TK_HEX, TK_DEC, TK_EQ,
	TK_NEQ, TK_AND, TK_DEREF, TK_REG,
  /* TODO: Add more token types */

};

static struct rule {
  const char *regex;
  int token_type;
} rules[] = {

  /* TODO: Add more rules.
   * Pay attention to the precedence level of different rules.
   */

  {" +", TK_NOTYPE},    // spaces
  {"0[xX][0-9a-fA-F]+", TK_HEX}, // hexadecimal
  {"[0-9]+u?", TK_DEC},		// decimal
	{"\\$[a-z0-9]+", TK_REG},      //register
  {"\\(", '('},					// left bracket
  {"\\)", ')'},					// right bracket
  {"\\*", '*'},					// multiply or ptr dereference
  {"\\/", '/'},					// divide
  {"\\+", '+'},         // plus
  {"\\-", '-'},					// minus
  {"==", TK_EQ},        // equal
	{"!=", TK_NEQ},				// not equal
	{"&&", TK_AND},				// and
};

#define NR_REGEX ARRLEN(rules)

static regex_t re[NR_REGEX] = {};

/* Rules are used for many times.
 * Therefore we compile them only once before any usage.
 */
void init_regex() {
  int i;
  char error_msg[128];
  int ret;

  for (i = 0; i < NR_REGEX; i ++) {
    ret = regcomp(&re[i], rules[i].regex, REG_EXTENDED);
    if (ret != 0) {
      regerror(ret, &re[i], error_msg, 128);
      panic("regex compilation failed: %s\n%s", error_msg, rules[i].regex);
    }
  }
}

typedef struct token {
  int type;
  char str[32];
} Token;

static Token tokens[50000] __attribute__((used)) = {};
static int nr_token __attribute__((used))  = 0;

static bool make_token(char *e) {
  int position = 0;
  int i;
  regmatch_t pmatch;

  nr_token = 0;

  while (e[position] != '\0') {
    if(nr_token >= ARRLEN(tokens)){
      printf("too many tokens (max %d)\n", (int)ARRLEN(tokens));
      return false;
    }

    /* Try all rules one by one. */
    for (i = 0; i < NR_REGEX; i ++) {
      if (regexec(&re[i], e + position,	1, &pmatch, 0) == 0 && pmatch.rm_so == 0) {
        char *substr_start = e + position;
        int substr_len = pmatch.rm_eo;

        Log("match rules[%d] = \"%s\" at position %d with len %d: %.*s",
            i, rules[i].regex, position, substr_len, substr_len, substr_start);

        position += substr_len;

        /* TODO: Now a new token is recognized with rules[i]. Add codes
         * to record the token in the array `tokens'. For certain types
         * of tokens, some extra actions should be performed.
         */

        switch (rules[i].token_type) {
          case TK_NOTYPE: break;
					case TK_REG:
          case TK_DEC:
          case TK_HEX: if(substr_len >= sizeof(tokens[0].str)){
                     		 printf("token is too long: %.*s\n", substr_len, substr_start);
                         return false;
                       }

                       tokens[nr_token].type = rules[i].token_type;
                       strncpy(tokens[nr_token].str, substr_start, substr_len);
                       tokens[nr_token].str[substr_len] = '\0';
                       nr_token++;
                       break;
          case '(':
          case ')':
          case '*':
          case '/':
          case '+':
          case '-':
					case TK_AND:
					case TK_NEQ:
          case TK_EQ: 
                      tokens[nr_token].type = rules[i].token_type;
                      nr_token++;
                      break;
        }

        break;
      }
    }

    if (i == NR_REGEX) {
      printf("no match at position %d\n%s\n%*.s^\n", position, e, position, "");
      return false;
    }
  }

  return true;
}

static bool check_parentheses(int p, int q){
  if(tokens[p].type == '(' && tokens[q].type == ')'){
    p++;
    q--;
    int top = 0;

    for (; p <= q; p++) {
      if (tokens[p].type == '(') {
        top++;
      }
      else if (tokens[p].type == ')' && top > 0) {
        top--;
      }
      else if(tokens[p].type == ')'){
        return false;
      }
    }

    return top == 0;
  }

  return false;
}

static int prec(int type) {
	if (type == TK_AND) {
		return 0;
	}
	else if (type == TK_EQ || type == TK_NEQ) {
    return 1;
  }
  else if(type == '+' || type == '-') {
    return 2;
  }
  else if(type == '*' || type == '/') {
    return 3;
  }
	else if(type == TK_DEREF) {
		return 4;
}

  return -1;
}

static word_t eval(int p, int q, bool* success) {
  if (p > q) {
    /* Bad expression */
    *success = false;
    return 0;
  }
  else if (p == q) {
    /* Single token.
     * For now this token should be a number.
     * Return the value of the number.
     */
    if (tokens[p].type != TK_DEC && tokens[p].type != TK_HEX && tokens[p].type != TK_REG) {
      *success = false;
      return 0;
    }

    word_t result;
    if (tokens[p].type == TK_DEC) {
      result = strtoull(tokens[p].str, NULL, 10);
    }
    else if (tokens[p].type == TK_HEX) {
      result = strtoull(tokens[p].str, NULL, 16);
    }
		else {
			result = isa_reg_str2val(tokens[p].str, success);
			if (!(*success)) {
				return 0;
			}
		}

    return result;
  }
  else if (check_parentheses(p, q) == true) {
    /* The expression is surrounded by a matched pair of parentheses.
     * If that is the case, just throw away the parentheses.
     */
    return eval(p + 1, q - 1, success);
  }
  else {
    /* We should do more things here. */
    int depth = 0;
    int op = TK_DEREF; //since this char is current max we can set the initial value to it
    int op_index = -1;
    for (int i = p; i <= q; i++) {
      if(depth < 0){
        *success = false;
        return 0;
      }
      if (tokens[i].type == '(') {
        depth++;
      }
      else if (tokens[i].type == ')') {
        depth--;
      }
      else if (prec(tokens[i].type) <= prec(op) && depth == 0 && prec(tokens[i].type) != -1) {
        op = tokens[i].type;
        op_index = i;
      }
    }

    if (depth != 0 || op_index == -1) {
      *success = false;
      return 0;
    }

		if(op == TK_DEREF) {
			word_t val = eval(op_index + 1, q, success);
			if(*success == true) {
				return vaddr_read(val, 4);
			}

			return 0;
		}

    word_t val1 = eval(p, op_index - 1, success);
    word_t val2 = eval(op_index + 1, q, success);
    if(*success == true) {
      switch (op) {
        case '+': return val1 + val2;
        case '-': return val1 - val2;
        case '*': return val1 * val2;
        case '/': if (val2 == 0) {
                    *success = false;
                    return 0;
                  }
                  return  val1 / val2;
        case TK_EQ: return val1 == val2; 
				case TK_NEQ: return val1 != val2;
				case TK_AND: return val1 && val2;
        default: assert(0);
      }
    }
    
    return 0;
  }
}

word_t expr(char *e, bool *success) {
  *success = true;
  if (!make_token(e)) {
    *success = false;
    return 0;
  }

  for (int i = 0; i < nr_token; i ++) {
		  if (tokens[i].type == '*' && (i == 0
				|| (tokens[i - 1].type != TK_DEC
				&& tokens[i - 1].type != TK_HEX
			 	&& tokens[i - 1].type != TK_REG
			 	&& tokens[i - 1].type != ')'))) 
					{
				tokens[i].type = TK_DEREF;
		}
	}

  /* TODO: Insert codes to evaluate the expression. */
  word_t result = eval(0, nr_token - 1, success);
  if(*success == true){
    return result;
  }
  
  return 0;
}
