/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   utils.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: fandre-m <fandre-m@student.42porto.com>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/09/18 17:07:38 by fandre-m          #+#    #+#             */
/*   Updated: 2026/12/09 16:12:10 by fandre-m         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

long long	current_time_ms(void)
{
	struct timespec	curr_time;
	long long		now;

	if (clock_gettime(CLOCK_MONOTONIC, &curr_time))
		return (error_msg("Monotonic clock failed to get current time.", -1));
	now = (long long)curr_time.tv_sec * 1000 + (curr_time.tv_nsec / 1000000);
	return (now);
}

int	error_msg(const char *msg, int error_value)
{
	fprintf(stderr, R "Error: %s\n" RST, msg);
	return (error_value);
}

int	get_deadline(long long remaining_ms, struct timespec *realtime)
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
