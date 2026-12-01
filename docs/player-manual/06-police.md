# 6. Police

Police are players. There is no roster to wait for in the alpha: anyone can sign up at the station and start the same minute.

## Join and go on duty

1. Go to the **police station** on the main street (east of the square; the gun store is next door). Press **F** at the **duty desk** (the punch clock).
2. First time only: pick **Apply**. In the alpha the desk **approves you on the spot**.
3. Pick **Clock in**. Your civilian clothes and pack are **stored** and you swap into the **police kit**: cap, dark turtleneck, trousers, officer harness, boots,
   an M9 pistol with two magazines, the **station car key**, a pager, **handcuffs** and a radio. **Clock out** at the same desk to swap back.
4. If you die on duty your shift ends; you keep the police gear and your civilian things come back when you respawn.
5. **Your pager** beeps with each dispatch call. When a car owner reports their car stolen, it also shows a line with the **plate and the car**. The line stays on the pager until an officer recovers the car or a chop shop scraps it.

**Pay** is handed over in **cash when you clock out**, by the second you were on duty, plus your **bonus**. One clock-in counts **at most 3 hours**
of pay and rank time, and time away from the game or standing idle does not count. Clock out and in again for a fresh shift.

| Rank | Pay per hour | Bonus cap per hour | Fine limit | On duty to rise |
|---|---|---|---|---|
| Cadet | $350 | $100 | $500 | 1 hour |
| Patrol | $375 | $75 | $1,000 | 2 hours |
| Senior Patrol | $400 | $50 | $2,500 | 4 hours |
| Sergeant | $410 | $40 | $4,000 | 8 hours |
| Lieutenant | $425 | $25 | $5,000 | top |

**Bonus:** a call closed as resolved (fine the suspect at the scene, or radio it from the car) earns **$15**, a suspect booked at the desk **$10**, a stolen car recovered to its owner **$20** (not your own car), and a prisoner driven to the Correctional Center gate after you signed the transfer log **$25**. The bonus stops at your rank's cap each hour (so shift plus bonus is at most $450 an hour at every rank) and is paid with your shift when you clock out. It survives a server restart. Fines go to the town, never to you.

A higher rank also promotes: at the **armory**, an officer above the new rank can promote you. Higher ranks draw bigger weapons (the M16A2, then the AKS-74U).

## The car

Three **police cars** (covered UAZ469 with a blue light bar) stand beside the station. The **station car key** in your kit opens and starts every one of them. Press
**F6** to lock or unlock a car (gamepad: press the right stick). Cycle the siren modes with the **right mouse button** (gamepad: click the left stick).
Station cars are not owned: they are back at the station after a restart.

**Car pool board.** On duty, press **F** at the car pool board and pick your rank's car ("Take the Cadet car": a white S105; "Take the Patrol car": the white UAZ469 with POLICE on the doors, Patrol and up). It stands in the bay in front of the board, unlocked for officers on duty. Taking another car sends your last one back, unless someone is sitting in it. A car above your rank is grayed out with the rank it needs.

**Tow truck.** The board also has the police tow truck (from Cadet). Park it beside a civilian car and use **Hook car** on the truck: it hooks the nearest player car within 15 m, and the toast shows its plate. Drive the truck into the impound lot and the car is towed there; its owner pays the tow fee at the impound desk. Police cars, a car someone sits in, a car reported stolen and a car not owned by a player cannot be hooked, and the truck hooks nothing while it stands in the impound lot. Hooked the wrong car? Use **Unhook car**. If the owner drives the hooked car away before you reach the lot, the hook lets go.

## Stop, cuff, search, arrest

An arrest is five steps: **cuff**, **escort**, **put in vehicle**, drive to the station, **book into jail** at the cell.

* **Search:** face a player within 2 m, press **F** to open the player menu and pick **Search**. Every item they carry is checked. Anything illegal for them is **seized and filed as an offense**.
  A pistol with a firearm permit is left alone. You see "Seized from <name>: ..." when something is taken.
* **Burn the plot:** at an illegal plant (a leaf crop, never a legal one) on duty, hold **Burn the plot** for 5 seconds. Every illegal plant within 4 m burns with a fire and gives no harvest and no pay. A civilian never sees the action. When a search finds leaf (green or dried) or cartons, a toast gives the load class: A up to 2 units, B up to 10, C above.
* **Search a car:** stand by a stopped car and pick **Search vehicle**. Cartons, bottles and other contraband in the trunk show up by class: "Found in the trunk: 2 tobacco, 1 alcohol". **Search again** within 5 minutes to **seize** them; the people in the car are charged. Legal goods stay in the car.
* **Cuff:** hold the **handcuffs** in your left hand and pick **Cuff** (a 2 second hold) on a player who is **downed, stunned, held up, or has their hands up and no weapon**.
  A cuffed player can walk but cannot hold anything. **Uncuff** frees them; you get the cuffs back.
  Cuffing a **wanted** player puts a **"Jail booking" waypoint** on your screen: that is where you book them.
* **Radar gun:** hold the radar gun, aim at a car (up to 150 m) and pick **Measure speed**. A toast shows the speed and the limit, and the class: **minor** (1 to 15 km/h over), **road** (16 to 30 over) or **serious** (over 30). Each class is a law-book charge. The gun is not issued in the kit yet.
* **Escort:** pick **Escort** on a cuffed suspect to walk them along. An uncuffed suspect cannot be escorted.
* **Put in vehicle:** at a police car pick **Put in vehicle** to seat your suspect, then drive to the station. At the station pick **Take out of vehicle**; they step out beside the car, still yours.
* **Book into jail:** walk the cuffed suspect to the **cell door** (the waypoint). Their action list then shows **Book into jail: full sentence** and
  **Book into jail: reduced (cooperated)** (half, at least 30 seconds). Pick one: they go into the cell, the cuffs come back to you. Booking is only offered at the jail.
* **Law book:** a book lies open on a desk at the station. Anyone can scroll on it and pick **Read: Criminal**, **Read: Traffic**, **Read: Narcotics** or **Read: Weapons**. The page lists that section's codes with the fine and the time for each; a code marked jail only has no fine. These are the amounts the booking desk charges.
* **Booking desk:** stand at the booking desk with the cuffed suspect beside you and pick **Book suspect**. The **charge sheet** opens on your screen: one row for each open crime report. Tick the charges (a charge that stacks under a higher one, or that would pass your rank limit, is grayed; a row over your limit shows its own fine and the word *capped*), check the **Total fine** and **Time in the cell** at the foot, and press **Sign**. The suspect then sees **Pay $X now** and **Take the time (N min)** on the desk and picks one. Paying takes the fine from the cash they carry first and their bank for the rest; the cuffs come off, the charges are cleared and they walk free. The money goes to the town, never to you. A suspect who can't cover the fine, or who takes the time, goes to the cell. A charge with only a fine still costs cell time when refused: a minute for every $60, at most 15 minutes. One booking at a time per suspect. Paid or jailed, the signed sheet takes the licenses its charges carry (reckless driving takes the driving license for 3 days, brandishing the firearm permit for 7; days are game days, 2 real hours each), and the suspect is told which and for how long. The license desk in the station porch turns a banned player away until the days run out.
* **Tickets:** pick **Write ticket** to hand a paper fine. The pad lists the offenses your rank may fine, priced in minutes of a civilian's work: minor road $50 to $75 (speeding up to 15 over, parking, inspection),
  road $150 to $250 (speeding 16 to 30 over, reckless driving, an overloaded vehicle), serious road $300 to $400 (speeding more than 30 over, a crash, driving without a license),
  weapons $250 to $800. Robbery, murder and the other violent charges are jail only, 10 to 15 minutes. Up to three unpaid tickets per person.
* **Spike strips and roadblocks** are in the kit.
* **Hands up:** a suspect presses **F7** (gamepad: right bumper + X). That counts as complying, so you can search and cuff them.

## Jail, fines and the wanted board

* The **cell** is inside the station; its gate reads "The cell is locked" to anyone who tries it. A sentence is **60 seconds per wanted level**, at most **15 minutes**. When it ends the wanted level drops by one.
  Time **in jail counts online time**: it pauses when you log out and survives a restart. A prisoner sees **"Jail: m:ss left"** at the top of their screen, and the cell door opens when it reaches zero.
* **Prison clothes:** at booking your clothes go into a **property bag** and you wear an olive prison coverall. What was in your pockets moves into the coverall's pockets; anything that does not fit is kept in the bag. When you are released (time served or bail) you get your own clothes back at once, and what is in the coverall's pockets, the sentence slip included, moves back into your clothes. The bag survives a logout and a restart.
* A prisoner can **work off time**: the **laundry tub**, the **kitchen sink** and the **yard broom** each take 24 to 30 seconds off after a short job (scaled to the 15 minute cap), with a 30 second wait between repeats of the same chore.
* **Bail:** a prisoner can use the **bail phone** in the cell to pay bail from their **bank** and walk out at once. Bail is **$150 per minute** left, at least **$500**. On your **first booking** bail is at most **$1,500**; after that you pay the full amount. Not enough in the bank, no bail; cash does not count.
* **After a prison break:** while escaped prisoners are out, every on-duty officer sees an **"Escapee, last seen"** mark on the map at each one's position. It moves every **30 seconds**, not live, and goes when the escapee gets away or is back in the cell. Cuff an escapee and the **Escort** row on them reads **Take back to cell**: they are in the cell at once, serving the time they had left plus **10 minutes** for the escape.
* **When the break is over** (everyone got away or is back inside, or the getaway time runs out), every player sees one notice with how many are out and how many are back inside. Each officer on duty gets a **$50 bonus per escapee taken back**, paid at clock-out and inside the hourly bonus cap, plus police XP. A prisoner taken back cannot be part of another break for **24 hours**; one who got away is free.
* A **ticket** is paid at the **punch clock of the station duty desk**, in **cash**, oldest first. After **30 minutes** unpaid it doubles. After another 30 minutes the person gets **+1 wanted** and a poster on the wanted board.
* The **wanted board** and the **case board** inside the station list who is wanted and why. The **dispatch board** shows reports from payphones.

## Calls, evidence and the armory

* Players call you from a **payphone**: *Report a crime*, *Report an emergency* or *Report someone suspicious*. An on-duty officer hears it on the radio and sees it on the board. The call also waits at the dispatch board: *Take a call* hands it to you with a waypoint to the phone it came from.
* **Close a call from the car.** After you take a call at the dispatch board, drive to the scene and use the radio rows at the driver door of your police car (the Cadet S105, the Patrol UAZ or the S1203 van): *Radio: call resolved*, *Radio: no one found* or *Radio: call unfounded*. You must be within 50 m of the scene. Only *resolved* earns the bonus, and never for a call you phoned in yourself. If you hold more than one call, the radio closes the one you are parked at.
* A player whose phoned-in calls are closed as *unfounded* three times in one day is charged with emergency line abuse, and their calls show as low priority on the board until the next day.
* On the radio, a **dispatcher** reads each call to you after a short squelch: what happened, then the place ("Robbery in progress. At the general store."). The written line follows on screen.
  A caller can ring once a minute; with nobody on duty nothing connects.
* The **armory** hands out kit by rank. The **evidence locker** is in the station.
* A fired **alarm** at the bank, a shop till or the cash van also goes to dispatch.

The station, the cars and the gun store are on the [Saint-Philippe map](maps.md) and the [crime map](maps.md#crime-and-police-saint-philippe).
