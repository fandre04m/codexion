/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   scheduler_utils.c                                  :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: fandre-m <fandre-m@student.42porto.com>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/27 18:10:59 by fandre-m          #+#    #+#             */
/*   Updated: 2026/11/27 19:41:58 by fandre-m         ###   ########.fr       */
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

void	commit_grant(t_coder *coder)
{
	coder->left_dongle->in_use = true;
	coder->right_dongle->in_use = true;
	heap_pop(coder->left_dongle);
	heap_pop(coder->right_dongle);
	coder->req_state = GRANTED;
}
