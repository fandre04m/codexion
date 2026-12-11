/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   scheduler.c                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: fandre-m <fandre-m@student.42porto.com>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/19 16:02:46 by fandre-m          #+#    #+#             */
/*   Updated: 2026/12/10 23:59:36 by fandre-m         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

int	scheduler_submit(t_coder *coder)
{
	safe_mutex_handle(&coder->sim->sim_mtx, M_LOCK);
	if (coder->sim->end_sim)
	{
		safe_mutex_handle(&coder->sim->sim_mtx, M_UNLOCK);
		return (1);
	}
	if (coder->req_state != NOT_SUBMITTED)
	{
		safe_mutex_handle(&coder->sim->sim_mtx, M_UNLOCK);
		return (error_msg("Repeated submission of dongle request.", 1));
	}
	coder->req_number = coder->sim->next_req_number;
	coder->sim->next_req_number++;
	coder->req_deadline = coder->last_comp_start + coder->sim->time_burnout;
	heap_insert(coder->left_dongle, coder);
	heap_insert(coder->right_dongle, coder);
	coder->req_state = PENDING;
	safe_mutex_handle(&coder->sim->sim_mtx, M_UNLOCK);
	return (0);
}

static bool	grant_dongles(t_coder *coder)
{
	bool	available;

	safe_double_mtx(coder, M_LOCK);
	available = both_dongles_available(coder);
	if (available)
	{
		coder->left_dongle->in_use = true;
		coder->right_dongle->in_use = true;
		heap_pop(coder->left_dongle);
		heap_pop(coder->right_dongle);
		coder->req_state = GRANTED;
		fprintf(stderr, "DEBUG: coder %d granted dongles %d and %d\n",
			coder->coder_id, coder->left_dongle->dongle_id,
			coder->right_dongle->dongle_id);
	}
	safe_double_mtx(coder, M_UNLOCK);
	return (available);
}

t_grant_res	scheduler_grant(t_coder *coder)
{
	t_grant_res	res;

	res = GRANT_WAIT;
	safe_mutex_handle(&coder->sim->sim_mtx, M_LOCK);
	while (res == GRANT_WAIT)
	{
		if (coder->sim->end_sim)
			res = GRANT_STOP;
		else if (!has_both_priorities(coder))
			res = GRANT_WAIT;
		else if (grant_dongles(coder))
		{
			res = GRANT_OK;
			safe_cond_handle(&coder->sim->state_changed, C_BROADCAST);
		}
		else
			res = GRANT_WAIT;
		if (res == GRANT_WAIT)
			scheduler_wait(coder);
	}
	safe_mutex_handle(&coder->sim->sim_mtx, M_UNLOCK);
	return (res);
}

void	release_dongles(t_coder *coder)
{
	long long	ready_at;

	safe_mutex_handle(&coder->sim->sim_mtx, M_LOCK);
	safe_double_mtx(coder, M_LOCK);
	ready_at = current_time_ms() + coder->sim->dongle_cooldown;
	coder->left_dongle->in_use = false;
	coder->right_dongle->in_use = false;
	coder->left_dongle->ready_at = ready_at;
	coder->right_dongle->ready_at = ready_at;
	safe_double_mtx(coder, M_UNLOCK);
	coder->req_state = NOT_SUBMITTED;
	safe_cond_handle(&coder->sim->state_changed, C_BROADCAST);
	safe_mutex_handle(&coder->sim->sim_mtx, M_UNLOCK);
	fprintf(stderr, "DEBUG: coder %d released dongles %d and %d\n",
		coder->coder_id, coder->left_dongle->dongle_id,
		coder->right_dongle->dongle_id);
}
