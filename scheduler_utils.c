/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   scheduler_utils.c                                  :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: fandre-m <fandre-m@student.42porto.com>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/27 18:10:59 by fandre-m          #+#    #+#             */
/*   Updated: 2026/12/09 20:16:26 by fandre-m         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

bool	has_both_priorities(t_coder *coder)
{
	return (heap_peek(coder->left_dongle) == coder
		&& heap_peek(coder->right_dongle) == coder);
}

bool	both_dongles_available(t_coder *coder)
{
	bool		left;
	bool		right;
	long long	current_ms;

	current_ms = current_time_ms();
	left = (!coder->left_dongle->in_use
			&& current_ms >= coder->left_dongle->ready_at);
	right = (!coder->right_dongle->in_use
			&& current_ms >= coder->right_dongle->ready_at);
	return (left && right);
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
