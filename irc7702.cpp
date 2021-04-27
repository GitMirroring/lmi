// Internal Revenue Code section 7702
//
// Copyright (C) 2021 Gregory W. Chicares.
//
// This program is free software; you can redistribute it and/or modify
// it under the terms of the GNU General Public License version 2 as
// published by the Free Software Foundation.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program; if not, write to the Free Software Foundation,
// Inc., 51 Franklin St, Fifth Floor, Boston, MA 02110-1301, USA
//
// https://savannah.nongnu.org/projects/lmi
// email: <gchicares@sbcglobal.net>
// snail: Chicares, 186 Belle Woods Drive, Glastonbury CT 06033, USA

#include "pchfile.hpp"

#include "irc7702.hpp"

#include "assert_lmi.hpp"
#include "oecumenic_enumerations.hpp"   // oenum_glp_or_gsp
#include "round_to.hpp"

#include <algorithm>                    // max(), min()

static round_to<double> const round_max_premium(2, r_downward);

irc7702::irc7702
    (std::vector<double> const& qc
    ,std::vector<double> const& glp_ic
    ,std::vector<double> const& glp_ig
    ,std::vector<double> const& gsp_ic
    ,std::vector<double> const& gsp_ig
    ,gpt_vector_parms    const& charges
    )
    :cf_(qc, glp_ic, glp_ig, gsp_ic, gsp_ig, charges)
{
}

/// Set initial guideline premiums.
///
/// The parameters used here may not be readily ascertainable when the
/// constructor executes. If the specified amount is given and an
/// illustration system is to determine the payment pattern as GLP or
/// GSP, then the only common complication is that premium loads may
/// change at a target-premium breakpoint, and a closed-form algebraic
/// solution is straightforward. But if the specified amount is to be
/// determined as a function of a given premium amount, then the
/// calculation is more complicated:
///  - target premium is generally a (not necessarily simple) function
///    of specified amount, which is the unknown dependent variable;
///  - a load per dollar of specified amount might apply only up to
///    some fixed limit;
///  - the amount of a QAB such as ADB might equal specified amount,
///    but only up to some maximum determined by underwriting;
/// so that the best approach is iterative--and that requires an
/// instance of this class to be created before the specified amount
/// is determined.
///
/// To support inforce illustrations, several inforce parameters are
/// passed from an admin-system extract, representing the historical
/// GPT calculations it has performed. The full history of relevant
/// transaction could be voluminous and is generally not available;
/// without it, those parameters cannot be validated here.

void irc7702::initialize_7702(gpt_scalar_parms const& arg_parms)
{
    assert_sanity(arg_parms);
    s_parms_ = arg_parms;
    if(s_parms_.issued_today)
        {
        glp_ = cf_.calculate_premium(oe_glp, s_parms_);
        gsp_ = cf_.calculate_premium(oe_gsp, s_parms_);
        }
    else
        {
        glp_            = s_parms_.inforce_glp     ;
        cum_glp_        = s_parms_.inforce_cum_glp ;
        gsp_            = s_parms_.inforce_gsp     ;
        // 7702 !! The other three /inforce_.*/ parameters are appropriately
        // double, but this one should be of currency type (and rounding
        // it either up or down here is wrong):
        cum_prems_paid_ = round_max_premium.c(s_parms_.inforce_cum_pmt);
        }
}

/// Handle an update notification from the client.
///
/// It is assumed that the client can call into this server, which
/// however cannot call back into the client. Therefore, the client
/// must periodically push a notification.
///
/// This implementation is correct for an illustration system that
/// restricts all changes that might constitute adjustment events to
/// policy anniversaries only. For an admin system, this function
/// would be called daily instead of annually, and increment_boy()
/// would be called only on anniversary.
///
/// 7702 !! reconsider this:
/// A current parameter object is passed as an argument. Arguably
/// enqueue_adj_event() therefore needs no such argument. At any rate,
/// that object should have no 'gross_1035' member--the 1035 amount is
/// an enqueue_exch_1035() argument, and not part of the tableau.
///
/// Alternative not pursued: Dispense with queuing; instead, add
/// two more arguments, and enqueue them here, thus:
///   enqueue_exch_1035          (queued_exch_1035_amt);
///   enqueue_prems_paid_decrease(queued_prems_paid_decrement);
///   enqueue_adj_event          (arg_parms);
/// But that would make the client responsible for assembling those
/// arguments correctly. It is better for the client simply to send
/// notifications as the need arises, relying on the server to handle
/// them correctly--not least because the server can be unit-tested
/// far more easily than the client.

currency irc7702::update(gpt_scalar_parms const& arg_parms)
{
    LMI_ASSERT(arg_parms == queued_parms_);

    if(queued_prems_paid_decrease_)
        {dequeue_prems_paid_decrease();}
    else
        {LMI_ASSERT(C0 == queued_prems_paid_decrement_);}

    if(queued_exch_1035_)
        {dequeue_exch_1035();}
    else
        {LMI_ASSERT(C0 == queued_exch_1035_amt_);}

    if(queued_adj_event_)
        {dequeue_adj_event();}
    else
        {LMI_ASSERT(arg_parms == s_parms_);}

    increment_boy();
    return force_out();
}

/// Accept payment up to limit; return any excess.
///
/// The excess (if any) is "returned" in the programming sense only,
/// and not in the accounting sense. If $100 is remitted when only $90
/// is allowed, then the entire remittance would be rejected by an
/// actual admin system. In the hypothetical world of illustrations,
/// the $100 is deemed to have been so rejected and replaced by a $90
/// remittance.
///
/// The "returned" excess is stored in a private data member in order
/// to complete the tableau, which provides a summary of a set of
/// transactions for testing and debugging. That member deliberately
/// has no accessor; clients must use this function's return value
/// only. That member is zeroed upon entry to this function. Unlike
/// adjustment events, payments need not be combined--there can be
/// more than one in a day--so the tableau reflects only the most
/// recent payment.

currency irc7702::accept_payment(currency payment)
{
    rejected_pmt_ = C0;

    if(C0 == payment)
        {return C0;}

    LMI_ASSERT(C0 < payment);
    currency const allowed = std::max(C0, guideline_limit() - cum_prems_paid_);
    currency const accepted = std::min(allowed, payment);
    rejected_pmt_ = payment - accepted;
    LMI_ASSERT(C0 <= rejected_pmt_);
    LMI_ASSERT(accepted + rejected_pmt_ == payment);
    cum_prems_paid_ += accepted;
    return rejected_pmt_;
}

/// Process an adjustment event.
///
/// A = guideline premium before change
/// B = guideline premium at attained age for new f3_bft and new dbo
/// C = guideline premium at attained age for old f3_bft and old dbo
/// New guideline premium = A + B - C
///
/// As '7702.html' explains, the endowment benefit
///   "is reset to the new SA upon each adjustment event, but only
///   with respect to the seven-pay premium and the quantity B in
///   in the A + B - C formula (¶5/4); the quantities A and C use
///   the SA immediately prior to the adjustment event."
/// Because gpt_scalar_parms::endt_bft specifies the endowment
/// benefit, it is not necessary to know the specified amount here.
///
/// Similarly, because gpt_scalar_parms::f3_bft specifies the
/// 7702(f)(3) benefit, the client can choose whether that means
/// death benefit (recommended) or specified amount--that choice
/// is not made here.

void irc7702::adjust_guidelines(gpt_scalar_parms const& arg_parms)
{
    // 7702 !! maintain a local duration, to validate s_parms.duration?

    assert_sanity(arg_parms);
    // There can be no adjustment event on the issue date.
    LMI_ASSERT(!arg_parms.issued_today);
    LMI_ASSERT(arg_parms == queued_parms_);

    gpt_scalar_parms const b_parms = arg_parms;

    gpt_scalar_parms c_parms = s_parms_;
    c_parms.duration     = b_parms.duration;
    c_parms.issued_today = b_parms.issued_today;

    s_parms_ = arg_parms;

    double const glp_a = glp_;
    double const gsp_a = gsp_;
    double const glp_b = cf_.calculate_premium(oe_glp, b_parms);
    double const gsp_b = cf_.calculate_premium(oe_gsp, b_parms);
    double const glp_c = cf_.calculate_premium(oe_glp, c_parms);
    double const gsp_c = cf_.calculate_premium(oe_gsp, c_parms);

    glp_ = glp_a + glp_b - glp_c;
    gsp_ = gsp_a + gsp_b - gsp_c;
}

/// Update cumulative guideline level premium on anniversary.
///
/// This implementation is correct for an illustration system that
/// restricts all changes that might constitute adjustment events to
/// policy anniversaries only. For an admin system, the effect of
/// adjustment events would be prorated.
///
/// The accumulation of GLP here is the reason why guideline-premium
/// data members are of type double rather than currency. If, say,
/// GLP is $50.00999, then after twenty years the sum is $1000.19
/// after rounding, as opposed to only $1000.00 if GLP were rounded.
/// Both the benefit and the cost may seem immaterial, but there are
/// two strong reasons for preferring the more precise calculation:
///  - This reference implementation may be used to validate another
///    system; the GPT is a bright-line test, and it would be wrong to
///    deem the other system incorrect just because it is precise.
///  - Retaining all available precision likewise facilitates testing
///    this code against manual spreadsheet calculations--agreement to
///    ten significant digits, say, is a more powerful witness to
///    accuracy than agreement to four.

void irc7702::increment_boy()
{
    // 7702 !! pass duration as an argument for consistency testing?
    ++s_parms_.duration;
    s_parms_.issued_today = false;
    cum_glp_ += glp_;
}

/// Enqueue a 1035 exchange, storing the gross amount of the exchange.
///
/// Asserted preconditions:
///  - No other 1035 exchange has been queued. In the rare case that
///    several policies are exchanged for one, the client is assumed
///    to have combined them.
///  - The exchange amount is nonnegative.
///  - The exchange occurs as of the issue date.
///
/// The exchange amount is required to be nonnegative, as negative
/// exchanges seem never to occur in practice. A 1035 exchange carries
/// over the basis, which may be advantageous even if the exchanged
/// amount is arbitrarily low or perhaps even zero.

void irc7702::enqueue_exch_1035(currency exch_amt)
{
    LMI_ASSERT(!queued_exch_1035_);
    LMI_ASSERT(C0 == queued_exch_1035_amt_);
    LMI_ASSERT(C0 <= exch_amt);
    LMI_ASSERT(s_parms_.issued_today);
    queued_exch_1035_ = true;
    queued_exch_1035_amt_ = exch_amt;
}

/// Enqueue a decrease in premiums paid, storing the decrement.
///
/// Asserted preconditions:
///  - No other such decrease has been queued.
///  - The decrement is positive.
///  - The decrease doesn't occur on the issue date.
///
/// The contemplated purpose is to net nontaxable withdrawals against
/// premiums paid (the client being responsible for determining the
/// extent to which they're nontaxable). This function could also
/// handle exogenous events that decrease premiums paid, such as a
/// payment returned to preserve a non-MEC, but it is assumed that no
/// such payment need be returned because an admin system would refuse
/// to accept it. If it is desired to accept multiple decrements, this
/// code would need to be modified to accumulate them.

void irc7702::enqueue_prems_paid_decrease(currency decrement)
{
    LMI_ASSERT(!queued_prems_paid_decrease_);
    LMI_ASSERT(C0 == queued_prems_paid_decrement_);
    LMI_ASSERT(C0 < decrement);
    LMI_ASSERT(!s_parms_.issued_today);
    queued_prems_paid_decrease_ = true;
    queued_prems_paid_decrement_ = decrement;
}

/// Enqueue a potential adjustment event.
///
/// Multiple adjustment events occurring on the same day must be
/// combined together and processed as one single change. In the
/// A + B - C formula, only the respective sets of arguments to
/// calculate_premium() matter. A's are already known. B's are
/// the same as A's except that the current duration is used. C's
/// simply represent the final state resulting from all changes
/// taken together, so they're just a snapshot of the applicable
/// arguments as of the moment before the combined change is
/// processed. Therefore, if multiple events occur asynchronously,
/// it is appropriate and correct to store a single snapshot of
/// C's arguments, overwriting any previously stored.

void irc7702::enqueue_adj_event(gpt_scalar_parms const& arg_parms)
{
    assert_sanity(arg_parms);
    queued_parms_ = arg_parms;
    queued_adj_event_ = true;
}

currency irc7702::rounded_glp     () const
{
    return round_max_premium.c(glp_);
}

currency irc7702::rounded_cum_glp () const
{
    return round_max_premium.c(cum_glp_);
}

currency irc7702::rounded_gsp     () const
{
    return round_max_premium.c(gsp_);
}

currency irc7702::cum_prems_paid  () const
{
    return cum_prems_paid_;
}

/// Dequeue a 1035 exchange.
///
/// Add the exchanged amount to cumulative premiums paid.
///
/// Asserted preconditions:
///  - The exchange occurs as of the issue date.
///  - Cumulative premiums paid equals zero.
///  - The exchange amount is nonnegative.
///  - The exchange amount does not exceed the guideline limit.

void irc7702::dequeue_exch_1035()
{
    LMI_ASSERT(s_parms_.issued_today);
    LMI_ASSERT(0 == s_parms_.duration);
    LMI_ASSERT(C0 == cum_prems_paid_);
    LMI_ASSERT(C0 <= queued_exch_1035_amt_);
    LMI_ASSERT(queued_exch_1035_amt_ <= guideline_limit());
    cum_prems_paid_ += queued_exch_1035_amt_;
    queued_exch_1035_ = false;
    queued_exch_1035_amt_ = C0;
}

/// Dequeue a decrease in premiums paid.
///
/// Subtract the decrement from cumulative premiums paid.
///
/// Asserted preconditions:
///  - The decrease doesn't occur on the issue date.
///  - The decrement is positive.

void irc7702::dequeue_prems_paid_decrease()
{
    LMI_ASSERT(!s_parms_.issued_today);
    LMI_ASSERT(C0 < queued_prems_paid_decrement_);
    cum_prems_paid_ -= queued_prems_paid_decrement_;
    queued_prems_paid_decrease_ = false;
    queued_prems_paid_decrement_ = C0;
}

/// Dequeue a potential adjustment event.
///
/// Delegate the real work to adjust_guidelines().

void irc7702::dequeue_adj_event()
{
    adjust_guidelines(queued_parms_);
    queued_adj_event_ = false;
}

/// Force money out of the contract to the extent necessary.
///
/// The amount forced out is stored in a private data member in order
/// to complete the tableau, which provides a summary of a set of
/// transactions for testing and debugging. That member deliberately
/// has no accessor; clients must use this function's return value
/// only. That member is zeroed upon entry to this function.

currency irc7702::force_out()
{
    forceout_amount_ = C0;

    if(cum_prems_paid_ <= guideline_limit())
        {return C0;}

    forceout_amount_ = cum_prems_paid_ - guideline_limit();
    cum_prems_paid_ -= forceout_amount_;
    return forceout_amount_;
}

currency irc7702::guideline_limit() const
{
    return round_max_premium.c(std::max(cum_glp_, gsp_)); // r_downward
}
