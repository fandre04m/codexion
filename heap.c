/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   heap.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: fandre-m <fandre-m@student.42porto.com>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/26 12:39:17 by fandre-m          #+#    #+#             */
/*   Updated: 2026/11/26 20:36:21 by fandre-m         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

t_coder	*heap_pop(t_dongle *dongle)
{
	t_coder	*coder;

	if (dongle->coder_count == 0)
		return (NULL);
	coder = dongle->wait_heap[0];
	if (dongle->coder_count == 2)
	{
		dongle->wait_heap[0] = dongle->wait_heap[1];
		dongle->wait_heap[1] = NULL;
	}
	else
		dongle->wait_heap[0] = NULL;
	dongle->coder_count--;
	return (coder);
}

int	heap_remove(t_dongle *dongle, t_coder *coder)
{
	if (dongle->coder_count == 0)
		return (error_msg("Heap is empty.", 1));
	if (coder == dongle->wait_heap[0])
		heap_pop(dongle);
	else
	{
		if (dongle->coder_count == 2 && coder == dongle->wait_heap[1])
		{
			dongle->wait_heap[1] = NULL;
			dongle->coder_count--;
		}
		else
			return (error_msg("Coder not found on heap.", 1));
	}
	return (0);
}

t_coder	*heap_peek(t_dongle *dongle)
{
	if (dongle->coder_count == 0)
		return (NULL);
	return (dongle->wait_heap[0]);
}

int	heap_insert(t_dongle *dongle, t_coder *coder)
{
	t_coder	*temp;

	if (dongle->coder_count == 2)
		return (error_msg("Unable to add coder to a full heap.", 1));
	else if (dongle->coder_count > 0 && dongle->wait_heap[0] == coder)
		return (error_msg("Coder already present in heap.", 1));
	else
		dongle->wait_heap[dongle->coder_count] = coder;
	dongle->coder_count++;
	if (dongle->coder_count == 2
		&& has_priority(dongle->wait_heap[1], dongle->wait_heap[0]))
	{
		temp = dongle->wait_heap[0];
		dongle->wait_heap[0] = dongle->wait_heap[1];
		dongle->wait_heap[1] = temp;
	}
	return (0);
}
