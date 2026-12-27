/* Ex Library.
   Copyright (C) 2001-2006 C.H Park <execunix@gmail.com>

This program is free software; you can redistribute it and/or modify it
under the terms of the GNU General Public License as published by the
Free Software Foundation; either version 3, or (at your option) any
later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program; see the file COPYING3.  If not see
<http://www.gnu.org/licenses/>.  */

#include <extimer.h>
#include <excore.h> //
#include <set>

ulong ex_timer_min_initial = 33;
ulong ex_timer_min_repeat = 33;

/////////////////////////////////////////////////////////////////////////////
// class ExTimerList

ulong ex_comp_value = 0;

struct ExTimerComp { // less traits
	bool operator () (const ExTimer* left,
					  const ExTimer* right) const {
		ulong left_diff = left->GetValue() - ex_comp_value;
		ulong right_diff = right->GetValue() - ex_comp_value;
		return (left_diff < right_diff);
	}
};

class ExTimerList : public std::multiset<ExTimer*, ExTimerComp>
{
public:
	ExTimerList() : std::multiset<ExTimer*, ExTimerComp>() { }
public:
	void  ClearList();
	int   Remove(ExTimer* timer);
	int   Insert(ExTimer* timer);
	ulong Invoke(const ulong ex_tick_count);
};

void
ExTimerList::ClearList()
{
	iterator i = begin();
	for (; i != end(); ++i)
		(*i)->flags = 0;
	clear();
}

int
ExTimerList::Remove(ExTimer* timer)
{
	iterator run_i = lower_bound(timer);
	iterator end_i = upper_bound(timer);
	for (; run_i != end_i; ++run_i) {
		if ((*run_i) == timer) {
			timer->f_actived = 0;
			erase(run_i);
			return 0;
		}
	}
	assert(run_i != end_i);
	return -1;
}

int
ExTimerList::Insert(ExTimer* timer)
{
	timer->f_actived = 1;
	if (insert(timer) == begin())
		ExWakeupMainThread();
	return 0;
}

ulong
ExTimerList::Invoke(const ulong ex_tick_count)
{
	ulong waittick;
	ulong tickdiff = ex_tick_count - ex_comp_value;
	while (!empty()) {
		iterator run_i = begin();
		ExTimer* timer = *run_i;
		if ((timer->value - ex_comp_value) > tickdiff) {
			waittick = timer->value - ex_tick_count;
			goto finish;
		}
		erase(run_i);
		timer->f_actived = 0;
		timer->f_invoked += 1; // increase invoked count
		if (timer->f_invoked == 0) // is overflow ?
			timer->f_invoked = 2;
		assert(timer->timer_cb.func);
		int r = timer->timer_cb(timer, &ExCallbackInfo(Ex_CbTimer));
		if ((r & Ex_Halt) == Ex_Halt) {
			waittick = 0xffffffff; // halt
			ExCore::SetHalt(r);
			goto finish;
		}
		if (r == Ex_End) // is destroyed in callback ?
			continue;
		if (timer->repeat == 0 ||
			timer->f_invoked == 0) // is stopped or restarted in callback ?
			continue;
		timer->value += timer->repeat;
		#if 1 // ¸ÔÅë¹æÁö
		if ((timer->value - ex_comp_value) <= tickdiff)
			timer->value = ex_tick_count + 9;
		#endif
		timer->f_actived = 1;
		insert(timer);
	}
	waittick = 0x7fffffff; // wait max tick
finish:
	ex_comp_value = ex_tick_count - 3600000;
	if (waittick < ex_timer_min_repeat)
		waittick = ex_timer_min_repeat;
	return waittick; // wait until next tick
}

static ExTimerList ex_core_timer_list;

ulong
ex_core_timer_list_invoke(const ulong ex_tick_count)
{
	return ex_core_timer_list.Invoke(ex_tick_count);
}

void
ex_core_timer_list_clearlist()
{
	ex_core_timer_list.ClearList();
}

/////////////////////////////////////////////////////////////////////////////
// class ExTimer realization

int
ExTimer::Stop()
{
	f_invoked = 0;
	if (!f_actived) // removed
		return 0;
	return ex_core_timer_list.Remove(this);
}

int
ExTimer::Start(ulong initial)
{
	Stop();
	assert(timer_cb.func);
	if (initial < ex_timer_min_initial)
		initial = ex_timer_min_initial;
	this->value = ex_tick_count + initial;
	return ex_core_timer_list.Insert(this);
}

ulong
ExTimer::SetRepeat(ulong repeat)
{
	if (repeat &&
		repeat < ex_timer_min_repeat)
		repeat = ex_timer_min_repeat;
	this->repeat = repeat;
	return repeat;
}

ulong
ExTimer::GetRemain() const
{
	if (!f_actived)
		return -1/*0xffffffff*/;
	return (value - ex_tick_count);
}

