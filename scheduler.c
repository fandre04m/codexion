/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   scheduler.c                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: fandre-m <fandre-m@student.42porto.com>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/19 16:02:46 by fandre-m          #+#    #+#             */
/*   Updated: 2026/11/27 16:35:21 by fandre-m         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

bool	has_priority(t_coder *a, t_coder *b)
{
	if (strcmp(a->sim->scheduler, "fifo") == 0)
		return (a->req_number < b->req_number);
	if (a->deadline != b->deadline)
		return (a->deadline < b->deadline);
	if (a->req_number != b->req_number)
		return (a->req_number < b->req_number);
	return (a->coder_id < b->coder_id);
}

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
	coder->deadline = coder->last_comp_start + coder->sim->time_burnout;
	heap_insert(coder->left_dongle, coder);
	heap_insert(coder->right_dongle, coder);
	coder->req_state = PENDING;
	safe_mutex_handle(&coder->sim->sim_mtx, M_UNLOCK);
	return (0);
}
