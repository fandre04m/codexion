/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   workers.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: fandre-m <fandre-m@student.42porto.com>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/10 13:01:27 by fandre-m          #+#    #+#             */
/*   Updated: 2026/12/10 23:54:15 by fandre-m         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static int	compile_phase(t_coder *coder)
{	long long	deadline;
	long long	curr_time;

	if (log_state(coder, "has taken a dongle", false)
		|| log_state(coder, "has taken a dongle", false))
		return (1);
	safe_mutex_handle(&coder->sim->sim_mtx, M_LOCK);
	deadline = coder->last_comp_start + coder->sim->time_burnout;
	curr_time = current_time_ms();
	if (coder->sim->end_sim || curr_time >= deadline)
	{
		safe_cond_handle(&coder->sim->state_changed, C_BROADCAST);
		while(!coder->sim->end_sim)
			safe_cond_wait(&coder->sim->state_changed, &coder->sim->sim_mtx);
		safe_mutex_handle(&coder->sim->sim_mtx, M_UNLOCK);
		return (1);
	}
	coder->last_comp_start = curr_time;
	log_state(coder, "is compiling", true);
	safe_mutex_handle(&coder->sim->sim_mtx, M_UNLOCK);
	if (!request_phase_wait(coder->sim, coder->sim->time_compile))
		return (1);
	return (0);
}

static int	debug_phase(t_coder *coder)
{
	if (log_state(coder, "is debugging", false))
		return (1);
	if (!request_phase_wait(coder->sim, coder->sim->time_debug))
		return (1);
	return (0);
}

static int	refactor_phase(t_coder *coder)
{
	if (log_state(coder, "is refactoring", false))
		return (1);
	if (!request_phase_wait(coder->sim, coder->sim->time_refact))
		return (1);
	return (0);
}

void	*coder_loop(void *arg)
{
	t_coder		*coder;
	int			res;

	coder = arg;
	while (1)
	{
		if (scheduler_submit(coder))
			return (NULL);
		if (scheduler_grant(coder) == GRANT_STOP)
		{
			clean_request(coder);
			return (NULL);
		}
		res = compile_phase(coder);
		release_dongles(coder);
		if (res)
			return (NULL);
		if (!check_completion(coder))
			return (NULL);
		if (debug_phase(coder))
			return (NULL);
		if (refactor_phase(coder))
			return (NULL);
	}
	return (NULL);
}

void	*single_coder(void *arg)
{
	t_coder	*coder;

	coder = arg;
	safe_mutex_handle(&coder->sim->sim_mtx, M_LOCK);
	if (!coder->sim->end_sim)
	{
		safe_mutex_handle(&coder->left_dongle->dongle_mtx, M_LOCK);
		coder->left_dongle->in_use = true;
		safe_mutex_handle(&coder->left_dongle->dongle_mtx, M_UNLOCK);
		log_state(coder, "has taken a dongle", true);
	}
	while (!coder->sim->end_sim)
		safe_cond_wait(&coder->sim->state_changed, &coder->sim->sim_mtx);
	safe_mutex_handle(&coder->sim->sim_mtx, M_UNLOCK);
	return (NULL);
}
