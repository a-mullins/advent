#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/queue.h>


struct machine {
	int target;
	int target_len; /* for printing purposes */
	int lights;
	int buttons[16];
	int buttons_len;
	int presses;
};


struct qentry {
	struct machine m;
	SIMPLEQ_ENTRY(qentry) entries;
};


SIMPLEQ_HEAD(machineq, qentry);


#define QPUSH(qp, machinep)						\
	do {								\
		struct qentry *qentryp = malloc(sizeof (struct qentry));\
		if (qentryp == NULL)					\
			exit(1);					\
		qentryp->m = *(machinep);				\
		SIMPLEQ_INSERT_TAIL((qp), qentryp, entries);		\
	} while(0)


struct slentry {
	int lights;
	SLIST_ENTRY(slentry) entries;
} *slentryp;


SLIST_HEAD(lights_list, slentry);


#define SLPUSH(sl, lightp)						\
	do {								\
		struct slentry *slentryp =				\
		    malloc(sizeof (struct slentry));			\
		if (slentryp == NULL)					\
			exit(1);					\
		slentryp->lights = *(lightp);				\
		SLIST_INSERT_HEAD((sl), slentryp, entries);		\
	} while(0)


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
		printf("%s\n", line);
		/* printf("%d %d %s\n", */
		/*        h(&ms.m[i]), */
		/*        ms.m[i].buttons_len, */
		/*        line); */
 		/* puts(line); */
	}

	/* /\* puts(""); *\/ */
	/* printf("Checking %d machines.\n", machines_len); */
	/* for (int i = 0; i < machines_len; i++) */
	/* 	sum += a_star(&machines[i], goal_pred, h); */
	/* /\* a_star(&machines[0], goal_pred, h); *\/ */
	bfs(&ms.m[0]);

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
  	char buf[256];
	int presses = 0;

	/* BFS needs a queue to keep track of the frontier. */
	struct machineq frontier; SIMPLEQ_INIT(&frontier);
	struct qentry *qentryp;
	
	/* List to note seen states so they aren't repeatedly re-explored. */
	struct lights_list seen_lights; SLIST_INIT(&seen_lights);
	struct slentry *slentryp;

	/* Append starting state to the queue. */
	machinetos(start, buf);
	printf("Starting state\n%s\n", buf);
	QPUSH(&frontier, start);


	while (!SIMPLEQ_EMPTY(&frontier)) {
	 	struct machine cur = SIMPLEQ_FIRST(&frontier)->m;
		SIMPLEQ_REMOVE_HEAD(&frontier, entries);

		SLPUSH(&seen_lights, &cur.lights);

		printf("\tChecking machine\n\t%s\n", buf);
		machinetos(&cur, buf);

		if (cur.lights == cur.target) {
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

			machinetos(&child, buf);
			printf("\tspawned child machine \n\t%s\n", buf);

			int seen = 0;
			SLIST_FOREACH(slentryp, &seen_lights, entries)
				if (slentryp->lights == child.lights) {
			    		seen = 1;
			    		break;
			  	}

			if (!seen) {
				puts("\t\tNot visited this light pattern yet.");
				/* We haven't explored this state yet,
				   but it might already be in the queue. */
				int queued = 0;
				SIMPLEQ_FOREACH(qentryp, &frontier, entries)
					if (qentryp->m.lights == child.lights) {
			    			queued = 1;
			    			break;
			  		}
				if (!queued) {
					puts("\t\tThis machine is not in the frontier; adding.");
					QPUSH(&frontier, &child);
				} else {
					puts("\t\tThis light pattern is already in the frontier; discarding.");
				}
			} else {
				puts("\t\tAlready seen this light pattern; discarding.");
			}
			puts("");
		}
	}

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
