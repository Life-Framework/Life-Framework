import { GoLink, PageHeader, Section, Stamp } from "@/components/ui";
import { DISCORD_URL, REPO_URL } from "@/lib/content";
import { shotAttrs, type Shot } from "@/lib/shots";

// Player-facing facts for the systems in the 0.3.0, 0.4.0 and 0.5.0 builds, written from
// docs/releases/*-notes.md, docs/features/*.md and the merged pull requests. No dates, no promises: if
// it is not built, it is not here. Every picture file must be listed in content/gallery.json.
type System = {
  id: string;
  title: string;
  epic?: number;
  lede: string;
  facts: { head: string; text: string }[];
  shot?: Shot;
  more?: Shot[];
};

// On the dev branch, not in a published build. Written from the merged village slot pull requests and
// docs/everon/places/<village>/. Say what each village has, never when it ships.
const DEV: System[] = [
  {
    id: "villages",
    title: "The six villages",
    lede: "Meaux, Montignac, Levie, Chotain, Entre-Deux and Laruns are being filled in one building at a time. This work is on the dev branch and comes in the next build.",
    facts: [
      {
        head: "Every building has a purpose",
        text: "Each enterable building in the villages is a home for sale, a shop, a resident's home, a civic building or locked, with a sign saying which. A home for sale has a house marker, a lit sale sign and a price. A building with no purpose is locked, with a sign.",
      },
      {
        head: "Meaux",
        text: "A town hall with a voiced office clerk behind the glass counter, a pub with a barkeeper, a general store, a lock-up garage with a bay lantern, a taxi rank, a town board with a bench, and a turf pole with a lamp, a bench and a bin. A resident townhouse has a name plate and a lit doorstep. Benches, bins, flowers and lamps line the street by five homes, and six parked cars stand around the village.",
      },
      {
        head: "Montignac",
        text: "A town hall with a clerk, a pub with a till and a barkeeper, a general store, a garage with a respray bay, a works office with desks and a clerk, a depot yard with lantern drums, a taxi rank, a town board and a dressed turf pole. 25 homes are for sale, four resident homes carry name plates, and the street has benches, lamps and six parked cars.",
      },
      {
        head: "Levie",
        text: "A town hall with a clerk, a pub with tables and a barkeeper, a general store with a clerk, a garage with a respray bay, a fuel depot lit for 22:00, a taxi rank, a town board on the main street and a turf corner with a bench, drums and a street lamp. Two resident homes have name plates and lit doorsteps. Homes are for sale with signs, and five parked cars stand along the street.",
      },
      {
        head: "Chotain",
        text: "A town hall with a clerk behind a desk, a pub with chairs and tables, a general store with goods on its shelves and no safe, a garage with a respray bay, a taxi rank, a town board and a turf pole with a lamp and a bench. A resident couple lives in the house slot, with a name plate and a lit doorstep. Homes are for sale, and six parked cars stand around the village.",
      },
      {
        head: "Entre-Deux",
        text: "A town hall with a voiced clerk, a desk, chairs and a Town Hall fascia, a lawn-side town board with a bench, a turf pole with a lamp, a bench and a bin, and homes for sale with signs and locks.",
      },
      {
        head: "Laruns",
        text: "A town hall with a voiced clerk, a chapel-square town board with a bench, a turf pole on the lawn with a bench, a bin, pots and a street lamp, and homes for sale with signs and locks.",
      },
      {
        head: "After dark",
        text: "Fascias, window glows, doorstep lanterns and bay lanterns are lit at 22:00, so a hall, a pub or a shop can be found at night. The gallery has before and after pictures.",
      },
    ],
    shot: { file: "6164/pub-night-after", alt: "The Meaux pub at 22:00, with its fascia and windows lit.", small: true },
    more: [
      { file: "6163/night-wide-after", alt: "The Meaux town hall at 22:00, with its windows lit.", small: true },
      { file: "6199/after-interior-day-after", alt: "Inside the Chotain town hall, with the clerk behind a desk.", small: true },
    ],
  },
];

const R050: System[] = [
  {
    id: "prison",
    title: "Doing time",
    lede: "A long sentence is served at the Everon Correctional Center, and an officer drives the prisoner there.",
    facts: [
      {
        head: "Cell or compound",
        text: "The station cell keeps sentences of 10 minutes or less. A longer one waits in the cell until an officer drives the prisoner to the Correctional Center on the east coast. If no officer comes within 5 minutes, the cell keeps the prisoner. At the compound a sentence is at most 30 minutes of online time.",
      },
      {
        head: "The transfer log",
        text: "An officer clocks in, picks Transfer log at the station duty desk and signs for a prisoner. The prisoner takes a seat in the vehicle and the officer drives to the compound gate. A finished run pays a $25 bonus at clock-out, inside the hourly cap. The run is dropped if the officer goes off duty, strays more than 30 m for 15 seconds, or takes longer than 20 minutes.",
      },
      {
        head: "Your own number",
        text: "Your clothes go into a property bag. The washed orange coverall shows NO. and your four-digit booking number on the chest and EVERON CORRECTIONS across the back. You get the same number at every booking. A normal release gives your clothes back at the gate; an escapee keeps the coverall.",
      },
      {
        head: "Work for time off",
        text: "The laundry, the kitchen and the workshop bench each take a minute off the term per shift, up to 40 percent of it. A shift also pays commissary tokens, never money. Spend them at the hatch in the work hall on a coffee or cigarettes.",
      },
      {
        head: "One call",
        text: "The visitor phone gives a prisoner one call per stay to a friend's pager.",
      },
      {
        head: "A fence on the map",
        text: "The compound is a Restricted area. A prisoner who walks out of it is an escapee, wanted for “Escaped custody” and shown on every on-duty officer's map until an officer takes them back to the cell.",
      },
      {
        head: "People and sound",
        text: "A warden, a cook, a property clerk and two inmates, dressed and voiced, and a prison ambience bed.",
      },
      {
        head: "A gang can break it",
        text: "When most of a crew's counted members serve at the compound, the prison break from 0.4.0 runs there. The escape phase opens the compound gate and two getaway points wait for the driver.",
      },
    ],
    shot: { file: "5662/numbered-coveralls-after", alt: "Two prisoners in numbered orange coveralls, with EVERON CORRECTIONS across the back." },
    more: [
      { file: "5749/r5749-h28-hatch-served-after", alt: "The compound work hall, with a toast reading Served at the hatch." },
      { file: "5742/f3-prison-after", alt: "The prison page of the F3 handbook, which explains the transfer, the compound and the work." },
    ],
  },
  {
    id: "turf",
    title: "Turf",
    lede: "Six villages, six poles. Raise one with your gang and take a cut of what is sold on the street.",
    facts: [
      {
        head: "One pole per village",
        text: "Meaux, Levie, Chotain, Montignac, Laruns and Entre-Deux each have a pole in the square and a 30 m circle around it. Stand inside alone and the pole is yours in 30 minutes. One member is enough, and no rival has to be online.",
      },
      {
        head: "Contests",
        text: "Two gangs at one pole freeze it. The holder standing alone wipes a rival's progress. When a rival starts to raise at your pole, your gang radio says so. A member needs a radio tuned to the gang's band to hear it.",
      },
      {
        head: "Street tax",
        text: "A held village takes 10 percent of illicit sales made within 200 m of the pole, paid into the holder's gang fund. The seller keeps 90 percent. A pole collects at most $1,500 per real day.",
      },
      {
        head: "A lapsed war costs a pole",
        text: "If a gang declares war at the registry desk and the target does not answer in time, the target loses its newest pole to the declarer. A war that was answered moves nothing.",
      },
      {
        head: "Seven quiet days",
        text: "When no member of a gang has been online for 7 real days, the gang loses every pole and every hideout lease. One member logging in starts the count again.",
      },
      {
        head: "Police take the flag down",
        text: "An officer on duty at a held pole has a Take the flag down row (hold 5 seconds). The village goes neutral and the officer earns a $100 duty bonus, inside the hourly cap. A hideout whose rent is paid cannot be captured.",
      },
      {
        head: "The flag shows",
        text: "The pole's cloth shows the holding gang's flag, white while nobody holds it, and changes when the pole is raised, lost or taken down, for everyone including players who join later.",
      },
    ],
    shot: { file: "5935/turf_war_meaux_held_by_a_1", alt: "The turf pole on the Meaux square, with the prompt naming the gang that holds it." },
    more: [
      { file: "5935/turf_war_chotain_held_by_a_2", alt: "The Chotain pole, with the church behind it." },
      { file: "5935/turf_war_levie_held_by_b_1", alt: "The Levie pole, held by a rival gang." },
    ],
  },
  {
    id: "reserve",
    title: "The reserve depot",
    lede: "The biggest job on the island: four people, one vault, and every officer on duty against them.",
    facts: [
      {
        head: "The crew",
        text: "Four from one gang cut the power at the substation, blow the outer door, drill the inner vault and carry four armored cash boxes out to a truck.",
      },
      {
        head: "The rota papers",
        text: "Ask the quartermaster at the north outpost. The papers cost $1,500, need the top underworld standing, belong to the gang and last 7 real days. They show when the guards change shift, and for the first 15 minutes after a change at most one guard stands.",
      },
      {
        head: "Who can start",
        text: "At the outer door the crew leader uses Start the reserve job. It needs four members, valid papers and enough police on duty (a Sergeant or higher counts double). One run per real day for the whole server, then a 6-hour wait.",
      },
      {
        head: "How a run goes",
        text: "Prep, breach, carry, escape. Cutting the substation darkens the floodlights and delays the alarm. The outer door takes 25 seconds to blow and the vault 90 seconds to drill. A box is a two-handed shoulder load, so you cannot hold a weapon with it. Drive all four more than 300 m from the door to get away. The run fails after 40 minutes.",
      },
      {
        head: "The take",
        text: "Set a box down and open it for $10,000 in marked notes, once. Marked notes wash at the laundering station at the usual rate.",
      },
      {
        head: "The alarm",
        text: "When the outer door opens, every officer on duty gets a dispatch call and a 10-minute timer runs on the HUD of the crew and the officers.",
      },
    ],
    shot: { file: "5712/place-reserve-depot-vault-after", alt: "The reserve depot seen from the road.", small: true },
  },
  {
    id: "supply",
    title: "Supply and craft",
    lede: "A board of daily runs, goods that grow more valuable while they wait, and a boat that brings something different each week.",
    facts: [
      {
        head: "The supply board",
        text: "A chalkboard shows three runs a day, picked from the quarry office, the fishing camp, the north outpost and the four lighthouses. Every hauler sees the same three, and a run pays once a day, $380 to $520 a hand-in.",
      },
      {
        head: "Waiting makes it worth more",
        text: "Aging counts real time, offline included, and survives a restart. Moonshine ages 8 hours in the still barn's barrel (64 bottles, $100 against $80). Apple juice ferments 2 hours in the orchard's barrel (40 bottles, $23 against $18). Planks season 4 hours in the lumber yard's stack (a batch of 200, $10 against $8).",
      },
      {
        head: "The boat crate",
        text: "What the Saturday boat leaves changes every week: cigarettes, imported spirits, medicine, radios or a case of watches. The north outpost buys it too, at about 85 percent of the south's price, one crate a day.",
      },
      {
        head: "Sell part of a crate",
        text: "Look at a buyer with a crate and pick Sell 1 plank from the crate or Sell half the crate. The rest goes into your pockets, and if they are full the game tells you to make room.",
      },
    ],
    shot: { file: "5719/supply-board-after", alt: "The supply board on the square.", small: true },
    more: [
      { file: "5717/orchard-barrel-after", alt: "The orchard barrel where juice ferments.", small: true },
      { file: "5725/crate-spirits-after", alt: "A crate of imported spirits from the Saturday boat.", small: true },
    ],
  },
  {
    id: "rank",
    title: "Rank and file",
    lede: "Police get a tow truck and, at the top, a helicopter.",
    facts: [
      {
        head: "The tow truck",
        text: "The motor pool board offers a Ural repair truck in police white and navy from Cadet. Hook car takes the nearest player-owned car within 15 m. Near the impound desk the car leaves the street. A police car, a car with someone in it and a stolen car are refused.",
      },
      {
        head: "Tow calls",
        text: "Dispatch posts a Tow call for a car nobody sits in whose owner is not within 50 m, once it has stood for a while.",
      },
      {
        head: "Cost and pay",
        text: "The owner pays a $150 tow fee on top of the impound release. The officer earns a $50 bonus inside the duty cap. Police stay the lowest paid job.",
      },
      {
        head: "The police helicopter",
        text: "A Lieutenant with a pilot license draws it at the hangar pad, in its own livery.",
      },
    ],
  },
  {
    id: "island-050",
    title: "Around the island",
    lede: "The first hours past 25, made easier to follow.",
    facts: [
      {
        head: "F2 past hour 25",
        text: "Four more rows, each with a place to go: buy the reserve rota, raise your crew's pole, read the supply board and (police only) take the tow truck.",
      },
      {
        head: "Rumors",
        text: "Barkeepers pass on voiced rumors that lead to the prison, the poles, the reserve rota and the supply board.",
      },
      {
        head: "The Courier",
        text: "New columns: who holds the villages, how many were sent to the Correctional Center (never a name), and the reserve story. The page never names a robber, a prisoner or an officer.",
      },
      {
        head: "The handbook",
        text: "F3 has new pages for prison, turf, the reserve and towing, and the player manual has four new chapters that quote the same numbers.",
      },
    ],
  },
];

const R040: System[] = [
  {
    id: "crew",
    title: "A crew of its own",
    lede: "Crime has a first rung for two or three friends, and a top rung that needs a full crew.",
    facts: [
      {
        head: "Fuel station job",
        text: "Walk in with a crew of two or more and hold the till. The take grows at $6 a second up to $1,800, split between the crew. No police are needed to start. The alarm calls police and names the crew size.",
      },
      {
        head: "Store safe",
        text: "The supermarket and the general store each have a crew safe. It needs one officer on duty and waits 45 minutes between jobs.",
      },
      {
        head: "Bank heist",
        text: "Open the staff door, drill the vault and get away. It needs three from one gang and two police on duty. The vault pays one bag of $15,000 and refills after three hours.",
      },
      {
        head: "Heist mask",
        text: "Marcel at the south outpost sells a charcoal-black rubber mask for $90. Wear it and an officer's report says the face was hidden.",
      },
    ],
    shot: { file: "heist-mask-chrome/heist-mask-worn-front-after", alt: "The heist mask worn on the street, from the front." },
  },
  {
    id: "hideouts",
    title: "Hideouts and house keys",
    lede: "A gang can lease a base of its own. Each of the four has one perk.",
    facts: [
      {
        head: "The lease",
        text: "Up to two hideouts per gang. The lease board takes $300 for the first day from the gang fund and $300 more each day. Two unpaid days in a row end the lease.",
      },
      {
        head: "Four perks",
        text: "The still barn has a press for the tobacco chain. The farm compound has a hidden garage that keeps one gang car. The bunker has a stash three times the base size. The hilltop mast doubles the range of your gang's radios.",
      },
      {
        head: "A members' stash",
        text: "Each hideout has one stash for members. Prospects have no rights to it, and it empties when the lease ends.",
      },
      {
        head: "House keys",
        text: "A house owner locks, unlocks and sets spawn at the house sign, buys up to three spare keys at $50 each and can change the locks. A key can be passed to a friend.",
      },
    ],
    shot: { file: "5408/lease-board-after", alt: "The lease board on a hideout wall." },
  },
  {
    id: "break",
    title: "The prison break",
    lede: "Jail has a way out now, and a cost for the officers who let it happen.",
    facts: [
      {
        head: "Ask Old Pascal",
        text: "A free gang member asks Old Pascal at the Saint-Philippe bar what is missing, and starts the job when nothing is. It needs a prisoner with at least five minutes left and police on duty.",
      },
      {
        head: "Four phases",
        text: "Prep for 10 minutes, a 90-second escape with two charges on the door, a 15-minute extraction at one of six getaway points, then the outcome. One break on the island at a time.",
      },
      {
        head: "Getting caught",
        text: "Officers see every escapee on the pager and can take them back to the cell. A retaken prisoner gets 10 more minutes and is barred from another break for 24 hours, and the officer earns a $50 bonus.",
      },
      {
        head: "Prison clothes",
        text: "At booking you wear an olive coverall and your clothes go into a property bag. A normal release gives it all back.",
      },
    ],
  },
  {
    id: "wings",
    title: "Wings and wheels",
    lede: "How much you carry decides which vehicle suits which job, and the airfield opens.",
    facts: [
      {
        head: "The carry ladder",
        text: "Pockets hold 2 sacks. A car holds 4, a pickup 6, a van 8, a truck 16 and a helicopter 4. Coal pays best by pickup, iron by van and lumber by truck. Load by hand: fill a sack, drag it into the vehicle, take it out at the other end.",
      },
      {
        head: "Pilot license",
        text: "Book the check at the flight school desk in the airfield control tower for $750, paid once. Answer a five-question written sheet, then fly a check flight through four gates.",
      },
      {
        head: "Civilian helicopter",
        text: "The hangar sells a white and red UH-1H for $14,000 with a license. You can put it away and keep it across a restart.",
      },
      {
        head: "Landing pads",
        text: "Inside a town's safe zone a helicopter must land within 20 m of a marked pad. Lighthouse supply runs pay $390 to $480 a crate, by truck or helicopter.",
      },
    ],
    shot: { file: "5295/pilot-seat-after", alt: "The view from the pilot's seat on the airfield apron." },
    more: [{ file: "5397/coal-run-1_sack_on_the_shoulder_at_the_coal_face", alt: "A sack of coal on the shoulder at the coal face." }],
  },
  {
    id: "south",
    title: "South and smoke",
    lede: "A camp on the south shore sells what the island does not, and a new chain runs from seed to carton.",
    facts: [
      {
        head: "The south outpost",
        text: "A barn camp with Marcel the trader, two guards and a safe circle. Nothing above a pistol, plus the gang radio, jeans, leaf seeds and the heist mask.",
      },
      {
        head: "The tobacco chain",
        text: "Plant leaf seeds on free ground or in a hidden clearing, dry the leaves at a rack, then roll four into a carton at your hideout's press. Only the gang that holds the hideout can use its press.",
      },
      {
        head: "Selling",
        text: "The south outpost pays $190 a carton and the north outpost $175, up to 6 each per day, at underworld tier 2. A watchdog farmer who sees a plot calls it in, and police can burn a plot.",
      },
      {
        head: "The weekly boat",
        text: "On Saturday at 19:00 UK time a smuggler's crate lands at the south cove for two hours. Haul it to the south outpost buyer. Radios tuned near the north outpost hear a hint on the pirate radio.",
      },
    ],
    shot: { file: "round-2026-11-30-new-b/boat_crate_close", alt: "The smuggler's crate on the south shore." },
    more: [{ file: "5260/place-outpost-south-camp-after", alt: "The south outpost barn camp.", small: true }],
  },
  {
    id: "island-040",
    title: "Around the island",
    lede: "Smaller things that make the first ten to 25 hours easier to read.",
    facts: [
      {
        head: "The Courier",
        text: "A fresh world prints a first edition listing the shops open to newcomers. Later editions report a prison break, a crew robbery, a hideout lease and contraband found.",
      },
      {
        head: "F2 past hour 10",
        text: "Four more rows once any trade reaches level 10: the crew job, the still barn lease, the south outpost and the pilot license.",
      },
      {
        head: "First-hour pay",
        text: "Apple picking pays about $380 an hour and fishing about $399, above the police entry rung. Miners' supply at Highstone sells pickaxes in three tiers.",
      },
    ],
    shot: { file: "5368/courier-first-edition-after", alt: "The first edition of The Everon Courier." },
  },
];

const R030: System[] = [
  {
    id: "work",
    title: "Mining, logging and smelting",
    lede: "Real jobs with real tools: dig it, cut it, smelt it and sell it.",
    facts: [
      {
        head: "Iron, start to finish",
        text: "Mine iron at Highstone hill, dig coal at the East Rise seam and smelt both into an iron bar at the furnace on the east compound. The furnace takes two iron nuggets and one coal and runs for a minute. If you lack the trade or level, the refusal says which.",
      },
      {
        head: "Coal",
        text: "The East Rise seam opens at Mining level 4. Sell coal lumps at the coal buyer by the power plant.",
      },
      {
        head: "Lumber",
        text: "Fell trees, saw the logs and sell planks and boards at the timber yard. Planks carry as bundles of four.",
      },
      {
        head: "Tools that wear",
        text: "Pickaxes, axes and rods come in three tiers: Worn, Standard and Fine. They wear down as you use them, and the hardware store's bench repairs and sharpens them for a fee.",
      },
      {
        head: "Levels and perks",
        text: "Every trade levels up with a sound and a card that names what the new level opens. At level 10 you pick a perk at the labor office: double yield, faster work or less tool wear. Your first shift of the day pays double experience for 30 minutes.",
      },
      {
        head: "Shift boards",
        text: "A board at the mine and the sawmill ranks the workers of the week.",
      },
    ],
    shot: { file: "3244/session-5-smelter-prompt-after", alt: "The smelter prompt: two nuggets and one coal make a bar." },
  },
  {
    id: "trucks",
    title: "Trucks and hauling",
    lede: "A truck license opens the truck yard, and a truck opens the heavy loads.",
    facts: [
      {
        head: "Truck license",
        text: "The truck check costs $300. An examiner lends you a truck and you drive four gates in order. A wrong turn fails the course, and you wait before a retake.",
      },
      {
        head: "Truck yard",
        text: "The yard on the north-east compound sells trucks to people with a truck license. Its price list marks which rows need the license, so you know before you save up.",
      },
      {
        head: "Loads",
        text: "A cargo truck bed takes a full load of logs. A full bed refuses the next one and says why.",
      },
      {
        head: "Impound",
        text: "A truck you left on the street across a restart goes to the impound. You collect it there for a fee.",
      },
      {
        head: "Export board",
        text: "At Hauling level 10 the board at the dock warehouse offers export orders: iron bars, coal or planks for the ships. Bring the goods to the crane spot and the hand-in pays. A short load pays nothing and is refused.",
      },
    ],
    shot: { file: "5144/truck-yard-sheet-after", alt: "The truck yard price list. Both trucks are marked as needing a truck license." },
  },
  {
    id: "police",
    title: "Police: the booking desk",
    lede: "Arrest someone and the paperwork is part of the game.",
    facts: [
      {
        head: "Booking",
        text: "Cuff someone and book them at the Saint-Philippe station. The officer ticks the charges on a charge sheet and signs. Nothing is charged until the officer signs.",
      },
      {
        head: "Pay or take the time",
        text: "The suspect chooses to pay the fine at once or take the time. Crimes that carry jail only offer the cell. Jail sentences top out at 15 minutes.",
      },
      {
        head: "My file",
        text: "Your F2 menu lists your tickets, your bookings and any license that was taken.",
      },
      {
        head: "Run a plate",
        text: "An officer can run the plate of the car in front and read the answer on the pager.",
      },
      {
        head: "Pay order",
        text: "Police duty is the lowest-paid steady work. Medics earn a little more, and civilian trades at the high tiers pay more than both. Police and medics also earn small bonuses for outcomes, capped per hour.",
      },
    ],
  },
  {
    id: "gangs",
    title: "Gangs and the north outpost",
    lede: "Found a crew, fly your flag and talk on your own radio channel.",
    facts: [
      {
        head: "Registry",
        text: "Found a gang at the registry in town for $250, pick a flag from the flag wall and invite people by scroll.",
      },
      {
        head: "Gang radio",
        text: "Buy a gang radio for $60 at the gun counter and tune it. Your gang shares a channel.",
      },
      {
        head: "North outpost",
        text: "A rebel camp in the pines with gate guards, a quartermaster and a chalk board. It sells a gang radio to anyone and a pistol once the camp knows you. A rifle needs more standing than that.",
      },
      {
        head: "Rumors",
        text: "Ask the barkeepers at the Chotain and Levie bars, and the shopkeepers, “Heard anything?” to hear a rumor. You get one a day.",
      },
    ],
    shot: { file: "4978/camp-night-after", alt: "An outpost at night, lit by lanterns and a fire, with guards behind the sandbags." },
  },
  {
    id: "homes",
    title: "Homes and cars",
    lede: "Buy a house, buy a car and see your name on both.",
    facts: [
      {
        head: "Buy a house",
        text: "A house nobody owns has a For sale sign. Stand at it with the price in carried cash and choose Buy house. You get the key, and the house stays yours after a server restart.",
      },
      {
        head: "SOLD",
        text: "Once a house or plot is sold, its sign reads SOLD for everyone, including players who join later.",
      },
      {
        head: "License plates",
        text: "Every car you can buy now draws its license plate, front and rear.",
      },
      {
        head: "Respray bay",
        text: "Park your own car on the pad at the garage and pick a paint job at the bench for $150.",
      },
      {
        head: "Garage",
        text: "Taking your car out of the garage shows one card with your plate. Its hazard lights blink and a marker shows it for 30 seconds, so you can find it.",
      },
    ],
    shot: { file: "sold-sign-board/sold_buyer_after_purchase", alt: "A SOLD sign beside a house door." },
  },
  {
    id: "shops",
    title: "Shops, signs and the night",
    lede: "The town looks lived in, at any hour.",
    facts: [
      {
        head: "Goods on the shelves",
        text: "The pharmacy, hardware store, general store, gun store, butcher, bakery and village bar show single items on their shelves instead of empty boards. Shop doors carry opening-hours plates.",
      },
      {
        head: "Readable price lists",
        text: "A price list shows six to eight rows at a time, and each lot names its own list, such as “Truck yard - price list”. Every row has a plain name.",
      },
      {
        head: "Gun counter",
        text: "It sells a pistol ($350) and a rifle ($1,500) with their magazines, all behind a firearm permit ($250). Scopes, holsters and a pouch are on the list, and so is the gang radio, which needs no permit.",
      },
      {
        head: "Night lighting",
        text: "At 22:00 the street lamps and shop fronts light up, and so do the insides of the hostel, pub, fuel station, gun counter, newsagent and registry. Lamps at the dock light the export board and the crane spot.",
      },
      {
        head: "Signs",
        text: "New signs mark the respray bay, the seed and feed barn, the labor office, the shift boards, the bus timetable and the road junctions into town.",
      },
      {
        head: "Voices and sounds",
        text: "The clerk, registrar, barkeepers and outpost people speak recorded lines. The church bell rings at 07:00, a ship’s horn sounds at 19:00 and a whistle starts the shift at the mine and the sawmill.",
      },
      {
        head: "Newsagent",
        text: "It sells the Everon Courier, a road map and a tourist map.",
      },
    ],
    shot: { file: "night-lamps-pub/bar-after", alt: "Inside the pub with the lights on: the bar, stools and the barman." },
  },
  {
    id: "first-hour",
    title: "Your first hour",
    lede: "From the hostel to steady work, with fewer cards in the way.",
    facts: [
      {
        head: "Steady work",
        text: "After you sell your juice at the market, a card titled “Find steady work” points you to the town board and the clerk. A sale reads “Sold for $18!”.",
      },
      {
        head: "What to do next",
        text: "Your F2 menu lists ways to earn a living. A row that pays nothing by the hour says “no wage”. Once every arrival errand is done, the F3 welcome guide opens on a What next page that sends you to F2.",
      },
      {
        head: "Map waypoints",
        text: "Shift-click on the map to set a waypoint, or on a place to set it there. It shows the distance, and Backspace clears it.",
      },
      {
        head: "Courier runs",
        text: "The pickup card says to carry the parcel to the delivery stop marked on your map and names your cash deposit, which comes back on delivery.",
      },
    ],
    shot: { file: "5124/market-find-steady-work-after", alt: "The market stall after a sale, with a Find steady work card on the right." },
  },
];

const SYSTEMS: System[] = [
  {
    id: "moderation",
    title: "Moderation",
    epic: 145,
    lede: "The server keeps a record of what happens between players, and staff have tools to read it.",
    facts: [
      {
        head: "Incident log",
        text: "Kills, damage, cash moves, downings, hold-ups, aimed weapons and admin actions are written to a log on the server. Players never see it.",
      },
      {
        head: "Game Master view",
        text: "A Game Master sees the incidents as markers around the camera, with what happened, how long ago and who was involved. Only administrators can open it.",
      },
      {
        head: "Report to staff",
        text: "Type /report in chat after something happens to you. It flags your incidents from the last ten minutes and staff are told. A second report within two minutes is refused.",
      },
      {
        head: "Hold up",
        text: "Face a player within 2 m with a weapon in hand and pick Hold up. Your hand goes up and both of you hear a beep. It changes nothing else except the log.",
      },
      {
        head: "Aimed weapons",
        text: "Keeping a raised weapon on another player for 3 seconds writes one row to the log.",
      },
      {
        head: "Lawless quarry",
        text: "The quarry north of the square is the one marked lawless area. Two red signs give the rules. For now it labels incidents and keeps wanted on. It has no fence or gate.",
      },
      {
        head: "Safe square",
        text: "On the spawn square you cannot hurt another player and they cannot hurt you. Weapons still fire.",
      },
    ],
    shot: { file: "243/quarry-sign-close", alt: "A red Lawless Area sign on a post beside the quarry lane." },
  },
  {
    id: "comms",
    title: "Comms",
    epic: 147,
    lede: "A call has to reach someone. Payphones, radios and dispatch boards carry it.",
    facts: [
      {
        head: "Payphones",
        text: "A booth takes one coin from the cash you carry. Pick Report a crime, Report an emergency or Report someone suspicious. An on-duty officer hears it on the radio and sees it on the wanted board. One call a minute per player. With nobody on duty nothing connects and no coin is taken.",
      },
      {
        head: "Where",
        text: "Payphones stand on the square, at the fuel station, outside the hospital and outside the police station.",
      },
      {
        head: "Dispatch boards",
        text: "The police board sits beside the wanted board at the station. The medic board is in the hospital. Read one to see open calls. An on-duty player can take a call, and the caller is told the unit is on the way.",
      },
      {
        head: "Radios and pagers",
        text: "The police duty kit has a radio on 41000 kHz and the medic kit one on 42000 kHz. Two officers hear each other, a civilian does not. The medic kit also has a pager that beeps for calls.",
      },
      {
        head: "Police scanner",
        text: "The fence sells one for $900 after two crimes. It chirps and shows a toast for every police or medic call. It is illegal: an officer who searches a wanted suspect takes it and files a charge.",
      },
    ],
    shot: { file: "250/police-board-call", alt: "The police dispatch board showing a crime reported at a fuel station." },
  },
  {
    id: "medic",
    title: "Medic",
    epic: 146,
    lede: "A lethal hit knocks a player down. Someone can still get to them in time.",
    facts: [
      {
        head: "Downed, not dead",
        text: "You lie on the ground, cannot move or act, take no further damage, and others can search you. NPCs still die as before.",
      },
      {
        head: "Bleed-out",
        text: "You bleed out after three minutes. A bandage, tourniquet or saline bag adds time, up to five minutes in all. Morphine adds none. Hold X (pad Y) after 30 seconds to give up, which is death. Disconnecting while downed is death too.",
      },
      {
        head: "Medic duty",
        text: "Clock in at the duty desk in the hospital. Anyone can, there is no roster. You swap to the medic kit and your civilian inventory is kept until you clock out, when duty pay is handed over in cash.",
      },
      {
        head: "Revive",
        text: "An on-duty medic within about two metres of a downed player can pick Revive. It comes first in the menu wherever the medic aims at the body. The patient gets up with a sliver of health and keeps what they carry.",
      },
      {
        head: "Medic calls",
        text: "Clock in at the clinic and casualties appear around the island: the mine, the woodlot, the farm, the dock and the roadside. The call shows on the board and your pager. Take it, draw an ambulance from the car pool, then treat the patient or carry them to a clinic bed. Treating and delivering pay bonuses at clock-out, up to an hourly cap.",
      },
      {
        head: "Load into a vehicle",
        text: "A downed body is loaded straight from where it lies: stand beside it with a vehicle's cargo seat within reach and pick Load into vehicle. A medic's bed delivery takes the body lying beside them. There is no carry or drag.",
      },
      {
        head: "Clinic and ambulance",
        text: "The village clinic has a ward with hospital beds. The ambulance waits in its bay by the road and runs its siren only while its driver is on duty.",
      },
      {
        head: "Bills on paper",
        text: "A medic's revive costs $100 and waking in hospital after a death costs $150, on 1989 paper, paid in cash at the desk. An unpaid hospital bill becomes bank debt.",
      },
    ],
    shot: { file: "263/hospital-ambulance-siren", alt: "An olive ambulance with a red light bar lit, parked beside the hospital." },
  },
  {
    id: "investigation",
    title: "Investigation",
    epic: 148,
    lede: "Crimes leave traces. Officers can follow them, and criminals have to earn their tools.",
    facts: [
      {
        head: "Witnesses",
        text: "Witnesses near a crime can describe the suspect. The description appears on the police wanted board, and an officer can pick Ask what you saw on a nearby NPC.",
      },
      {
        head: "Evidence",
        text: "After a crime, shots near it leave casings and dropped items get a paper marker. A clocked-in officer bags them and logs the bags at the evidence locker beside the armory. Read case file lists what is on file.",
      },
      {
        head: "The fence",
        text: "Vince works behind the old barn at the north-west edge of the village. He sells crime tools only to proven criminals: a drill after 3 completed crimes, a breaching charge after 5, a keycard after 8. The crime count is hidden from players.",
      },
      {
        head: "Serials",
        text: "Each fence tool carries a serial. Use Read serial to see it. A serial on a bagged tool puts the buyer's name on the wanted card. Serials survive a restart.",
      },
      {
        head: "Bank vault",
        text: "The vault door opens only to a fence tool. Opening it files a crime report like any other.",
      },
      {
        head: "Cash van",
        text: "A van parks at the bank, the general store and the fuel station in turn. Its box opens to a drill and drops three money bags behind it. The money is cash in a bag, never a bank balance.",
      },
      {
        head: "Police armory",
        text: "The armory cabinet at the station opens to the fence keycard or a charge, and always radios every on-duty officer. The weapons inside carry serials booked to whoever took them.",
      },
      {
        head: "Taser",
        text: "The station desk holds a taser. Fired within about ten metres it drops the target into the real down state: the body ragdolls and falls, cannot move or shoot for eight seconds, then wakes lying prone instead of snapping upright. An NPC falls on his back and gets up.",
      },
    ],
    shot: { file: "271/fence-list", alt: "The fence's list of tools with prices and an order slip." },
  },
  {
    id: "underworld",
    title: "Underworld",
    epic: 410,
    lede: "Locks, stolen cars and an illegal still, each with a way for police to find it.",
    facts: [
      {
        head: "Lockpick",
        text: "The fence sells one for $250 with no record needed. It is a stack, and each opened lock or snapped pick wears one use. Picking takes 6 to 20 seconds depending on your level. It opens, slips or snaps. The yard gate, the bank vault and the jail door cannot be picked.",
      },
      {
        head: "Steal a car",
        text: "A locked car will not start without its key. Pick its lock, get in, and use Hotwire the ignition at the wheel. It takes 6 to 15 seconds and can fail, and a failure may be heard. The car is then marked stolen.",
      },
      {
        head: "Reporting and recovery",
        text: "The owner can use Report the car stolen and the plate goes on the wanted board. An officer can Check the plate on any car and Recover stolen vehicle on a reported, empty one, which returns it to the owner's garage.",
      },
      {
        head: "Chop shop",
        text: "In a walled yard behind the chain barrels, park a stolen car beside the engine crane, take it apart, and take the cash and parts. It pays 30 percent of the car's value and two spare parts. More hands strip it faster. The car is gone for good and the yard takes nothing for five minutes.",
      },
      {
        head: "Moonshine",
        text: "Mash at a barrel, then distill at a still. There is no menu and no progress bar: you hold the action and the prompt says how far along the batch is. Every worker adds to the same batch, so two workers finish a barrel in half the time. The crates are what the barn-to-pub convoy pays for.",
      },
      {
        head: "Smoke and smell",
        text: "A working site gives off smoke, and players within range notice the smell. Officers get a message and dispatch logs a police call, at most one per site every five minutes.",
      },
      {
        head: "Searches",
        text: "An officer can search a player or a vehicle for moonshine. The more is carried, the better the chance. A find seizes the goods and files a charge. Searching the same target again within two minutes finds nothing.",
      },
    ],
    shot: { file: "418/m2_418_still_smoke_officer_client3_1", alt: "Grey smoke over a still and its workers, seen by an officer." },
  },
  {
    id: "village",
    title: "The village",
    epic: 0,
    lede: "The playtest town the systems above run in.",
    facts: [
      {
        head: "General store",
        text: "A walk-in village shop: goods stand on the shelves as real items and are paid for at the till inside. Walking out unpaid trips the bell box on the shop front and the shopkeeper shouts after you. The price list still sells over the counter.",
      },
      {
        head: "Drug store",
        text: "A pharmacy on the north row of the main street, under the vanilla DROGERIE fascia: self-serve aspirin, gauze and tourniquets, a pharmacist in a white coat behind the counter, and a dispensary that sells morphine and saline to licensed medics only.",
      },
      {
        head: "Supermarket",
        text: "A walk-in supermarket with gondolas, coolers and three tills. Goods come off the shelves and are paid for at a till; walking out unpaid sets the alarm going, calls police dispatch and raises the wanted level.",
      },
      {
        head: "Town board",
        text: "A cork board of eight index cards on the spawn square: work, shops, bank, police recruitment, hospital, car lot, organizations and rules. Each card says where its place is, and Set waypoint marks it on screen with the distance.",
      },
      {
        head: "Spawn square",
        text: "The payphone moved off the tree to the edge of the square. The clerk has a desk and chair, and a handcart stands by the benches on the north side.",
      },
      {
        head: "Market square",
        text: "Five stalls stand on cobbled ground under red cloth canopies on wooden posts, with chalk price boards, sacks, a handcart and a delivery van. The juicer sits on one table.",
      },
      {
        head: "Bank vault",
        text: "The strong room sits against the bank's east wall. Its front matches the bank's light plaster, with a corrugated hood and a caged lamp over the door.",
      },
      {
        head: "Ore rocks",
        text: "Iron rocks read as stone, with the ore only in the cracks and thin veins.",
      },
      {
        head: "Paperwork",
        text: "The fine ticket, receipt, hospital bill, sentence slip and R-89 ID card are printed 1989 forms.",
      },
      {
        head: "Object models",
        text: "The cement bag, police scanner, post parcel, moonshine still, smelter furnace and dispatch console now have period models.",
      },
    ],
  },
];

const NOT_YET = [
  "A fence, a gate or lawless-only rules at the quarry (the zone and its signs are in)",
  "A police mission board",
  "A general crafting bench",
  "World events",
  "Police helicopter lettering and a tow truck light bar",
];

// What the release notes list as not yet played live. Nothing here is hidden: a feature on this page can still be on this list.
const ROUGH = [
  "Nobody has played 0.4.0 or 0.5.0 with a full crew of real people. The prison transfer, the tow run and the turf war were driven by test players with a real server restart in the middle. The reserve night was run with test members for most of the crew.",
  "The prison break and the compound break have tests and a restart proof, but no gang has run one with real police and a drive to a getaway point.",
  "Voices and sounds start in a log pass, but nobody has judged them by ear. Expect uneven volume or timing, and the new prison, rumor and ambience sounds were not part of that pass.",
  "The flights are checked by test players, not by a person at the keys. Aging and the boat crate were not replayed end to end in the last run, though their rules and the barrel's restart passed.",
  "Some new places have rough edges: the turf pole is hidden by a plank fence from some sides, the tow truck has no lettering or light bar, and the impound desk reads as a plain block.",
  "This is still an alpha server. A wipe is announced 24 hours before it happens.",
];

function Pictures({ shots }: { shots: Shot[] }) {
  return (
    <div className="grid gap-6 content-start">
      {shots.map((shot) => {
        const a = shotAttrs(shot);
        return (
          <figure key={shot.file} className="photo">
            <img
              src={a.src}
              srcSet={a.srcSet}
              sizes="(min-width: 1024px) 480px, 100vw"
              width={1280}
              height={720}
              alt={shot.alt}
              loading="lazy"
              decoding="async"
              className="h-auto aspect-video w-full object-cover"
            />
            <figcaption>{shot.alt}</figcaption>
          </figure>
        );
      })}
    </div>
  );
}

function SystemSection({ s, kicker }: { s: System; kicker: string }) {
  const shots = [...(s.shot ? [s.shot] : []), ...(s.more ?? [])];
  return (
    <Section
      id={s.id}
      kicker={kicker}
      title={s.title}
      aside={s.epic ? <GoLink to={`${REPO_URL}/issues/${s.epic}`}>Discussion on GitHub</GoLink> : undefined}
    >
      <div className={`grid gap-10 ${shots.length ? "lg:grid-cols-[1.5fr_1fr] lg:items-start" : ""}`}>
        <div>
          <p className="lede muted mb-6 max-w-3xl">{s.lede}</p>
          <dl className="border-t-2 border-ink">
            {s.facts.map((f) => (
              <div key={f.head} className="grid gap-x-6 gap-y-1 py-3 border-b border-rule md:grid-cols-[10rem_1fr]">
                <dt className="font-semibold">{f.head}</dt>
                <dd>{f.text}</dd>
              </div>
            ))}
          </dl>
        </div>
        {shots.length > 0 && <Pictures shots={shots} />}
      </div>
    </Section>
  );
}

const GROUPS: { id: string; kicker: string; label: string; systems: System[] }[] = [
  { id: "dev", kicker: "On the dev branch", label: "On the dev branch, in the next build", systems: DEV },
  { id: "r050", kicker: "New in 0.5.0", label: "0.5.0: a contested island", systems: R050 },
  { id: "r040", kicker: "New in 0.4.0", label: "0.4.0: crews, hideouts and the air", systems: R040 },
  { id: "r030", kicker: "New in 0.3.0", label: "0.3.0: jobs, trucks and a town that lives", systems: R030 },
];

const Index = ({ systems }: { systems: System[] }) => (
  <>
    {systems.map((s, i) => (
      <span key={s.id}>
        {i > 0 && " · "}
        <a href={`#${s.id}`} className="link">{s.title}</a>
      </span>
    ))}
  </>
);

const Features = () => (
  <>
    <PageHeader kicker="Features" title="What the island does">
      <p>
        A life and roleplay game on 1989 Everon: real cash, keys in your pocket, police, medics, crews, prison and turf, in a world you
        walk through instead of a menu. This page lists what is built, release by release, newest first. The first group is on the dev branch and comes in the next build. The{" "}
        <a href="/manual/" className="link">player manual</a> says how to play each part, and the{" "}
        <a href={DISCORD_URL} className="link">Discord</a> is where sessions are announced.
      </p>
      <p className="text-[1rem] muted">
        <strong className="text-ink">Built does not mean played by a crowd.</strong> Everything below is merged and was checked in test
        runs on the island. The server takes a release when it is published, and Discord says which one it runs. The{" "}
        <a href="#rough-edges" className="link">rough edges</a> list what a person has not yet played live.
      </p>
      {GROUPS.map((g) => (
        <p key={g.id} className="text-[1rem] muted">
          <a href={`#${g.systems[0].id}`} className="link font-semibold">{g.label}</a>: <Index systems={g.systems} />
        </p>
      ))}
      <p className="text-[1rem] muted">
        Earlier: <Index systems={SYSTEMS} />
      </p>
    </PageHeader>

    {GROUPS.map((g) =>
      g.systems.map((s) => <SystemSection key={s.id} s={s} kicker={g.kicker} />),
    )}

    {SYSTEMS.map((s) => (
      <SystemSection key={s.id} s={s} kicker={s.epic ? "Living town" : "Playtest village"} />
    ))}

    <Section id="rough-edges" kicker="Know before you play" title="Rough edges">
      <ul className="grid gap-2 max-w-3xl list-disc pl-5">
        {ROUGH.map((n) => (
          <li key={n}>{n}</li>
        ))}
      </ul>
    </Section>

    <Section id="not-built" kicker="Not built" title="Not built yet" aside={<Stamp tone="ink">Not released</Stamp>}>
      <ul className="grid gap-2 mb-8 max-w-3xl list-disc pl-5">
        {NOT_YET.map((n) => (
          <li key={n}>{n}</li>
        ))}
      </ul>
      <div className="flex flex-wrap gap-x-8 gap-y-3">
        <a href="/manual/" className="btn btn-ghost">Player manual</a>
        <a href={DISCORD_URL} className="btn btn-ghost">Join the Discord</a>
        <GoLink to="/gallery">Gallery</GoLink>
        <GoLink to="/news">News</GoLink>
        <GoLink to="/docs/features">Full feature notes</GoLink>
      </div>
    </Section>
  </>
);

export default Features;
