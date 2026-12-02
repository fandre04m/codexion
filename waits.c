/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   waits.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: fandre-m <fandre-m@student.42porto.com>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/18 12:22:10 by fandre-m          #+#    #+#             */
/*   Updated: 2026/12/02 14:51:03 by fandre-m         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static int	get_deadline(long long remaining_ms, struct timespec *realtime)
{
	long long		seconds;
	long long		millisecs;
	long long		nano_secs;

	if (clock_gettime(CLOCK_REALTIME, realtime))
	{
		return (error_msg("Realtime clock failed to get current time.", -1));
	}
	seconds = remaining_ms / 1000;
	millisecs = remaining_ms % 1000;
	nano_secs = millisecs * 1000000;
	realtime->tv_sec += seconds;
	if (realtime->tv_nsec >= 1000000000 - nano_secs)
	{
		realtime->tv_nsec -= 1000000000 - nano_secs;
		realtime->tv_sec++;
	}
	else
		realtime->tv_nsec += nano_secs;
	return (0);
}

bool	request_phase_wait(t_sim *sim, long long to_wait)
{
	bool			phase_finished;
	long long		phase_end;
	long long		remaining_ms;
	struct timespec	realtime;

	phase_finished = false;
	phase_end = current_time_ms() + to_wait;
	safe_mutex_handle(&sim->sim_mtx, M_LOCK);
	while (!sim->end_sim && phase_end > current_time_ms())
	{
		remaining_ms = phase_end - current_time_ms();
		if (remaining_ms <= 0)
			break ;
		if (get_deadline(remaining_ms, &realtime))
		{
			safe_mutex_handle(&sim->sim_mtx, M_UNLOCK);
			return (phase_finished);
		}
		safe_cond_timedwait(&sim->state_changed, &sim->sim_mtx, &realtime);
	}
	if (!sim->end_sim && current_time_ms() >= phase_end)
		phase_finished = true;
	safe_mutex_handle(&sim->sim_mtx, M_UNLOCK);
	return (phase_finished);
}

static void	cooldown_wait(t_sim *sim, long long left_ready,
						  long long right_ready)
{
	long long		deadline;
	long long		current_ms;
	long long		remaining_ms;
	struct timespec	realtime;

	current_ms = current_time_ms();
	if (left_ready > current_ms && (right_ready <= current_ms
		|| left_ready < right_ready))
		deadline = left_ready;
	else if (right_ready > current_ms)
		deadline = right_ready;
	else
		return ;
	remaining_ms = deadline - current_ms;
	if (get_deadline(remaining_ms, &realtime))
		return ;
	safe_cond_timedwait(&sim->state_changed, &sim->sim_mtx, &realtime);
	return ;
}

void	scheduler_wait(t_coder *coder)
{
	bool		in_use;
	long long	left_ready;
	long long	right_ready;

	if (!has_both_priorities(coder))
	{
		safe_cond_wait(&coder->sim->state_changed, &coder->sim->sim_mtx);
		return ;
	}
	safe_double_mtx(coder, M_LOCK);
	in_use = coder->left_dongle->in_use || coder->right_dongle->in_use;
	left_ready = coder->left_dongle->ready_at;
	right_ready = coder->right_dongle->ready_at;
	safe_double_mtx(coder, M_UNLOCK);
	if (in_use)
	{
		safe_cond_wait(&coder->sim->state_changed, &coder->sim->sim_mtx);
		return ;
	}
	else if (left_ready <= current_time_ms() && right_ready <= current_time_ms())
		return ;
	else
		cooldown_wait(coder->sim, left_ready, right_ready);
	return ;
}
