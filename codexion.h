/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   codexion.h                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: fandre-m <fandre-m@student.42porto.com>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/09/15 19:25:06 by fandre-m          #+#    #+#             */
/*   Updated: 2026/12/10 18:54:34 by fandre-m         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef CODEXION_H
# define CODEXION_H

# include <pthread.h>
# include <stdbool.h>
# include <stdio.h>
# include <stdlib.h>
# include <string.h>
# include <unistd.h>
# include <limits.h>
# include <errno.h>
# include <time.h>

/*
 *  ASNI Escape sequence for bold colored text.
 *  usage:
 *		printf(R"This is red text."RST);
 *	Use RST to reset color back to default.
 */
# define RST "\033[0m"  /* Reset to default color */
# define R "\033[1;31m" /* Bold red */
# define G "\033[1;32m" /* Bold green */
# define W "\033[1;37m" /* Bold white */

// type definitons for convenience.
typedef pthread_mutex_t	t_mtx;
typedef pthread_cond_t	t_cond;
typedef struct s_sim	t_sim;
typedef struct s_coder	t_coder;

/*--------- Enums ---------*/

typedef enum e_thread_op
{
	T_CREATE,
	T_JOIN
}	t_thread_op;

typedef enum e_mutex_op
{
	M_INIT,
	M_LOCK,
	M_UNLOCK,
	M_DESTROY
}	t_mutex_op;

typedef enum e_cond_op
{
	C_INIT,
	C_DESTROY,
	C_WAIT,
	C_TIMEDWAIT,
	C_SIGNAL,
	C_BROADCAST
}	t_cond_op;

typedef enum e_stop_reason
{
	STOP_NONE,
	STOP_BURNOUT,
	STOP_ALL_COMPLETE,
	STOP_ERROR
}	t_stop_reason;

typedef enum e_clean_stage
{
	CLEAN_NONE,
	CLEAN_SIM_MTX,
	CLEAN_COND,
	CLEAN_OUTPUT
}	t_clean_stage;

typedef enum e_req_state
{
	NOT_SUBMITTED,
	PENDING,
	GRANTED
}	t_req_state;

typedef enum e_grant_res
{
	GRANT_OK,
	GRANT_WAIT,
	GRANT_STOP
}	t_grant_res;

/*-------- Structs --------*/
typedef struct s_dongle
{
	int			dongle_id;
	bool		in_use;
	long long	ready_at;
	t_mtx		dongle_mtx;
	t_coder		*wait_heap[2];
	int			coder_count;
}	t_dongle;

struct s_coder
{
	int			coder_id;
	long long	last_comp_start;
	t_dongle	*left_dongle;
	t_dongle	*right_dongle;
	int			n_compiles;
	bool		finished;
	t_req_state	req_state;
	long long	req_number;
	long long	req_deadline;
	pthread_t	thread_id;
	t_sim		*sim;
};

struct s_sim
{
	int				n_coders;
	int				time_burnout;
	int				time_compile;
	int				time_debug;
	int				time_refact;
	int				req_compiles;
	int				dongle_cooldown;
	char			*scheduler;
	long long		sim_start_time;
	t_mtx			sim_mtx;
	bool			end_sim;
	t_stop_reason	stop_reason;
	int				finished_coders;
	t_cond			state_changed;
	t_dongle		*dongles;
	t_coder			*coders;
	t_mtx			output_mtx;
	pthread_t		monitor_t;
	t_clean_stage	clean_stage;
	int				dongle_init;
	long long		next_req_number;
};

/*--------- Utils ---------*/
int			error_msg(const char *error, int error_value);
long long	current_time_ms(void);
int			get_deadline(long long remaining_ms, struct timespec *realtime);

/*-------- Parsing --------*/
int			parse_input(t_sim *sim, char **av);

/*--------- Init ----------*/
int			init_data(t_sim *sim);
void		init_sim_times(t_sim *sim);

/*------- Handlers --------*/
int			safe_mutex_handle(t_mtx *mutex, t_mutex_op op);
int			safe_double_mtx(t_coder *coder, t_mutex_op op);
int			safe_cond_handle(t_cond *cond, t_cond_op op);
int			safe_cond_wait(t_cond *cond, t_mtx *mutex);
int			safe_cond_timedwait(t_cond *cond, t_mtx *mutex,
				const struct timespec *deadline);
int			safe_pthread_create(pthread_t *thread,
				void *(*loop)(void *), void *coder);
int			safe_pthread_join(pthread_t *thread);

/*------ Simulation -------*/
void		sim_start(t_sim *sim);

/*------- Heap Ops --------*/
int			heap_insert(t_dongle *dongle, t_coder *coder);
t_coder		*heap_peek(t_dongle *dongle);
t_coder		*heap_pop(t_dongle *dongle);
int			heap_remove(t_dongle *dongle, t_coder *coder);

/*------- Scheduler -------*/
bool		has_priority(t_coder *a, t_coder *b);
int			scheduler_submit(t_coder *coder);
bool		has_both_priorities(t_coder *coder);
bool		both_dongles_available(t_coder *coder);
t_grant_res	scheduler_grant(t_coder *coder);
void		release_dongles(t_coder *coder);

/*-------- Workers --------*/
void		*single_coder(void *arg);
void		*coder_loop(void *arg);

/*------ Work Utils -------*/
int			check_completion(t_coder *coder);

/*-------- Monitor --------*/
void		*monitor_loop(void *arg);

/*-------- Logging --------*/
int			log_state(t_coder *coder, char *msg, bool sim_mtx_held);
void		log_burnout(t_coder *coder, char *msg);

/*--------- Waits ---------*/
bool		request_phase_wait(t_sim *sim, long long to_wait);
void		scheduler_wait(t_coder *coder);

/*------- Stoppers --------*/
bool		record_stop(t_sim *sim, t_stop_reason reason, bool sim_mtx_held);

/*------- Cleaning --------*/
int			clean_sim(t_sim *sim);
void		clean_request(t_coder *coder);

#endif
