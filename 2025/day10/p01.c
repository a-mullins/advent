#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "alist.h"
#include "heapq.h"


struct machine {
	int target;
	int target_len; /* for printing purposes */
	int lights;
	int buttons[16];
	int buttons_len;
	int presses;
};


int str_to_machine(char *, struct machine *);
void machinetos(struct machine *, char *);
int bfs(struct machine *start);
int intcmp(const void *, const void *);


int
main(void)
{
	struct { struct machine m[256]; unsigned char len; } ms = {0};
	char line[1024];
	while (NULL != fgets(line, sizeof (line), stdin) && ms.len < 256)
		str_to_machine(line, &ms.m[ms.len++]);

	/* char line[1024]; */
	for (int i = 0; i < ms.len; i++) {
		memset(line, (int)'\0', sizeof (line));
		machinetos(&ms.m[i], &line[0]);
		printf("%d %d %s\n",
		       h(&ms.m[i]),
		       ms.m[i].buttons_len,
		       line);
 		/* puts(line); */
	}

	/* /\* puts(""); *\/ */
	/* printf("Checking %d machines.\n", machines_len); */
	/* for (int i = 0; i < machines_len; i++) */
	/* 	sum += a_star(&machines[i], goal_pred, h); */
	/* /\* a_star(&machines[0], goal_pred, h); *\/ */

	/* printf("%lld\n", sum); */
	return 0;
}


int
str_to_machine(char *line, struct machine *m)
{
	/* Seek to the first char after [. */
	line += strcspn(line, "[");
	if (*line == 0) /* No '[' was found. */
		return 0;
	line++;

	/* Process light pattern target. */
	int shift = 0;
	while (*line == '.' || *line == '#' ) {
		if (*line == '#')
			m->target = m->target ^ (1 << shift);
		m->target_len++;
		shift++;
		line++;
	}

	/* Seek to the first char after a (. */
SEEKBUT:line += strcspn(line, "(");
	if (*line != '(') /* No '(' was found. */
		return 0;
	line++;

	/*
	 * There are no 2 digit button indicies, so we only need to
	 * know how to convert 0-9.
	 */
CONVDIG:if (!isdigit(*line)) /* Invalid format. */
		return 1;
	m->buttons[m->buttons_len] ^= 1 << (*line - '0');
	line++;

	/* If the next character is a ',' we repeat. */
	if (*line == ',') {
		line++;
		goto CONVDIG;
	}

	/* If it is a ')' we close out this button and look for the next one. */
	if (*line == ')') {
		m->buttons_len++;
		line++;
		goto SEEKBUT;
	}

	return 0;
}


void
machinetos(struct machine *m, char *s)
{
	/* char *s_o = s; */
	*s++ = '[';
	for (int i = 0; i < m->target_len; i++)
	{
		*s++ = m->target & (1 << i) ? '#' : '.';
	}
	*s++ = ']';
	*s++ = ' ';

	*s++ = '[';
	for (int i = 0; i < m->target_len; i++)
	{
		*s++ = m->lights & (1 << i) ? '#' : '.';
	}
	*s++ = ']';
	*s++ = ' ';

	for (int button_i = 0; button_i < m->buttons_len; button_i++)
	{
		*s++ = '(';
		for (int j = 0; j < m->target_len; j++)
		{
			if (m->buttons[button_i] & (1 << j)) {
				*s++ = j + '0';
				*s++ = ',';
			}
		}
		s--;
		*s++ = ')';
		*s++ = ' ';
	}
        sprintf(s, "button-presses %d", m->presses);
}


int
bfs(struct machine *start)
{
	struct heapq *hq = heapq_new(sizeof (struct machine));
	struct alist *explored = alist_new(sizeof (int));
	int err;
	char buf[256];
	int presses = 0;

	/* machinetos(start, buf); */
	/* printf("Starting state\n%s\n", buf); */

	heapq_push(hq, start, 0);

	/* machinetos((struct machine *)heapq_peek(hq), buf); */
	/* printf("After push state\n%s\n", buf); */


	while (!heapq_empty(hq)) {
		struct machine cur = *(struct machine *)heapq_peek(hq);
		heapq_pop(hq);
		alist_push(explored, &cur.lights);

		/* printf("\tChecking machine\n\t%s\n", buf); */
		/* machinetos(&cur, buf); */

		if (pred(&cur)) {
			machinetos(&cur, buf);
			printf("\tSolution found:\n\t%s\n", buf);
			presses = cur.presses;
			break;
		}

		/*
		 * Generate children.
		 * For each child, filter out states already seen,
		 * then push to the queue with priority equal to hamming
		 * distance from the goal
		 */
		for (int i = 0; i < cur.buttons_len; i++) {
			struct machine child = cur;
			child.presses++;
			child.lights ^= cur.buttons[i];

			/* machinetos(&child, buf); */
			/* printf("\tspawned child machine \n\t%s\n", buf); */

			alist_qsort(explored, intcmp);
			ssize_t res = alist_bsearch(explored, &child.lights, intcmp);
			if (res < 0) {
				/* puts("\t\tNot seen this light pattern yet."); */
				/* We haven't explored this state yet,
				   but it might already be in the queue. */
				res = heapq_in(hq, &child);
				if (res == 0) {
					/* puts("\t\tThis machine is not in the queue."); */
					/* printf("\t\tAdding with priority %d\n", h(&child)); */
					heapq_push(hq, &child, child.presses);
				} else {
					/* puts("\t\tThis light pattern is already in the queue; discarding."); */
				}
			} else {
				/* puts("\t\tAlready seen this light pattern; discarding."); */
			}
			/* puts(""); */
		}
	}

	/* alist_free(explored, NULL); */
	heapq_free(hq, NULL);
	return presses;
}


int
intcmp(const void *p, const void *q)
{
	int n = *(int *)p;
	int m = *(int *)q;
	if (n < m) return -1;
	if (n > m) return  1;
	else       return  0;
}
