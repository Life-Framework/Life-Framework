# 16. The reserve depot

The biggest job on the island: a crew of four buys a week's guard rota at the north outpost, cuts the power, blows the
outer door and the vault, and carries four armored cash boxes out to a truck, against every officer on duty. This page is
for the crew, and for the officers who answer the alarm. For the smaller jobs see [Crime](07-crime.md).

## What is on the island today

The rules, the rota papers, the alarm, the substation cut, the cash boxes and the *Courier* story are live, and the depot's
vault and substation switch stand on the island. The vault is restocked with four cash boxes each real day.

## Who can start a run

At the depot's **outer door**, the crew leader uses **Start the reserve job**. All of this must be true; the game tells
you which one is missing.

| Rule | Value |
|---|---|
| You are a civilian | "Only civilians can hit the reserve depot." |
| You are in a gang | "The reserve depot is a gang job. Join a gang first." |
| A crew from that gang is with you | **4** members, standing beside you |
| The gang has a valid rota | "Buy the rota papers first." |
| Police on duty | A weight of **3**. An officer counts 1, a Sergeant or higher counts **double** |
| No run yet today | **One run per real day, for the whole server**. The day counts as soon as a run starts, whatever happens |
| The big-job lock is free | Only one big job runs at a time: the pharmacy, the bank vault, the prison break and the reserve share one lock. After a run the reserve has its own **6 hour** cooldown |

## The rota papers

Ask the **quartermaster at the north outpost** about the depot rota. The row shows only there.

| Thing | Value |
|---|---|
| Price | **$1,500** cash. A short purse is refunded |
| Who | A civilian in a gang, with **underworld standing of Respected** (the top step; the quartermaster says "not known" below it) |
| Valid for | **7 real days** from the day of purchase; asking again while they are valid just shows them again, for nothing |
| What you get | A paper sheet: the guard shifts and the days left |

The papers belong to the gang, and they survive a restart.

## The guards

The depot's guards stand their posts on the shifts the papers show, in in-game hours:

| Shift | Guards |
|---|---|
| 06:00 to 14:00 | 2 |
| 14:00 to 22:00 | 2 |
| 22:00 to 06:00 | 1 |

For the first **15 minutes** after a change of shift **at most one** guard stands. That is the window. A guard who lies
stunned for **30 seconds** raises the alarm.

## The run

A run walks four phases, in order: **prep**, **breach**, **carry**, **escape**.

1. **Prep.** Cut the **substation**. This works only in prep, once per run. The depot floodlights go dark and the alarm is
   delayed by **60 seconds**: the door or a stunned guard still raises it, but the officers' call and the timer start a
   minute later.
2. **Breach.** Arm the charge on the **outer door** (25 seconds to blow): your crew's charge ends prep and starts the
   breach. Only then can the **inner vault** be drilled
   (90 seconds). Both refuse outside the breach phase: "The depot's door and vault are not ready to be breached yet", and
   "The vault is behind the outer door. Blow the door first."
3. **Carry.** The vault holds **four armored cash boxes**. A box is a **two-handed shoulder load**, so you cannot hold a
   weapon with it: drawing one drops the box. Load the box into the trunk of your getaway truck. With all four loaded
   the run moves on to the escape.
4. **Escape.** Drive the boxes away from the depot: once no box is left within **300 m** of the outer door, the crew
   got away. Set a box down on the ground and **Open the cash box**: it pays
   **$10,000 in marked notes**, once, and the box is gone. It will not open while you carry it or while it is in a trunk
   ("Set the box down first"), nor within **300 m** of the vault ("Too close to the depot. Get it somewhere safe first."). Marked
   notes are washed at the laundering station at the usual rate.

A run that does not get away ends **failed**: the whole crew is down, cuffed, jailed or gone, or **40 minutes** pass
before the boxes leave. A failed run's boxes go back to the vault, wherever they are, logging off included.

## The alarm

When the **outer door opens**, one dispatch call, "Alarm at the reserve depot", goes to **every officer on duty** and nobody
else. A timer line runs on the HUD of the crew and the officers, counting down from **10 minutes** ("Reserve alarm: 9:30").
A second trigger in the same run files no second call.

## The *Courier*

The *Courier* prints it. A run that gets away: "Reserve depot hit; police seek four". A run that fails: "Robbers taken at
the reserve depot". The page never names a robber. A called-off run is no news.

## A restart

A run never survives a restart. One in progress ends as **failed**, the big-job lock is free (with its full cooldown), and
everyone online is told. The rota papers and the day's run are kept. **Every cash box is taken out of every pack, trunk and
locker on a restart**, so no box carries over: the boxes come back only in the vault.

## If you are on duty

You get the alarm call and the timer. A Sergeant or higher counts double toward the weight of 3, so one Sergeant and
one officer is enough.

## Quick facts

| Thing | Value |
|---|---|
| Crew | **4** from one gang |
| Police on duty | weight **3**, a Sergeant counts double |
| Runs | **1 per real day**, server-wide |
| Rota | **$1,500** at the north outpost, Respected, **7 days** |
| Cash boxes | **4**, **$10,000** each, marked |
| Substation cut | alarm delayed **60 seconds** |
| Alarm timer | **10 minutes** |
