/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   monitor.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: fandre-m <fandre-m@student.42porto.com>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/03 14:17:01 by fandre-m          #+#    #+#             */
/*   Updated: 2026/12/09 18:38:34 by fandre-m         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static bool	check_burnout(t_coder *coder)
{
	long long	current_ms;
	long long	deadline;

	if (coder->sim->end_sim || coder->finished)
		return (false);

	current_ms = current_time_ms();
	deadline = coder->last_comp_start + coder->sim->time_burnout;
	if (current_ms < deadline)
		return (false);
	if (!record_stop(coder->sim, STOP_BURNOUT, true))
		return (false);
	log_burnout(coder, "burned out");
	return (true);
}

static long long	smaller_deadline(t_sim *sim)
{
	int			i;
	long long	curr_deadline;
	long long	new_deadline;

	i = -1;
	curr_deadline = LLONG_MAX;
	new_deadline = LLONG_MAX;
	while (++i < sim->n_coders)
	{
		if (!sim->coders[i].finished)
		{
			new_deadline = sim->coders[i].last_comp_start + sim->time_burnout;
			if (new_deadline < curr_deadline)
				curr_deadline = new_deadline;
		}
	}
	return (curr_deadline);
}

void	*monitor_loop(void *arg)
{
	t_sim			*sim;
	int				i;
	long long		deadline;
	struct timespec	realtime;

	sim = arg;
	safe_mutex_handle(&sim->sim_mtx, M_LOCK);
	while (!sim->end_sim)
	{
		i = -1;
		while (++i < sim->n_coders)
		{
			if (check_burnout(&sim->coders[i]))
				break ;
		}
		if (sim->end_sim)
			break ;
		deadline = smaller_deadline(sim) - current_time_ms();
		if (deadline <= 0)
			continue ;
		get_deadline(deadline, &realtime);
		safe_cond_timedwait(&sim->state_changed, &sim->sim_mtx, &realtime);
	}
	safe_mutex_handle(&sim->sim_mtx, M_UNLOCK);
	return (NULL);
}
