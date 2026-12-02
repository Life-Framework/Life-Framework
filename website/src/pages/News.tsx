import { Link } from "react-router-dom";
import { GoLink, PageHeader, Section } from "@/components/ui";
import { PLAYTEST_DOWNLOAD_URL } from "@/lib/release";

// What is new in each playtest build, in player words. Newest first. Add a new entry at the top
// when a build is released; the pictures are in content/gallery.json (`featured` or `usedByPages`),
// which is what converts them to webp, and they come from website/public/docs-images/.

type Shot = { id: string; caption: string };
type Entry = {
  anchor: string;
  title: string;
  newHeading: string;
  tag: string;
  label: string;
  // Shown beside the title: the player manual for a release, the zip for a playtest build.
  download?: boolean;
  intro: string;
  added: { title: string; text: string }[];
  fixed: string[];
  shots: Shot[];
};

const ENTRIES: Entry[] = [
  {
    anchor: "release-0-5-0",
    title: "Life Framework 0.5.0 (alpha)",
    newHeading: "New in 0.5.0",
    tag: "0.5.0",
    label: "Release notes",
    intro:
      "0.5.0 makes the island contested: a Correctional Center for long sentences, a turf pole in each of six villages, a reserve depot job for a crew of four, a supply board with goods that age, and a tow truck and helicopter for police. These notes are a draft until the release candidate has been replayed, and nobody has played them yet with a full crew of real people. This is still an alpha, so a wipe can come with 24 hours' notice.",
    added: [
      {
        title: "Doing time",
        text: "A sentence over ten minutes is served at the Everon Correctional Center. An officer signs for the prisoner at the station desk and drives them there for a $25 bonus. Prisoners wear a numbered orange coverall, work the laundry, kitchen or workshop for time off, earn commissary tokens and get one phone call.",
      },
      {
        title: "A gang can break the compound",
        text: "When most of a crew serves at the compound, the prison break from 0.4.0 runs there, with two getaway points for the driver.",
      },
      {
        title: "Turf",
        text: "Each of six villages has a pole. Stand at it alone for 30 minutes to raise it for your gang. A held village takes 10 percent of illicit sales near the pole, up to $1,500 a day. Rivals can contest it, a lapsed war costs a pole, seven quiet days lose everything, and police can take the flag down for $100.",
      },
      {
        title: "The reserve depot",
        text: "A crew of four buys the rota papers at the north outpost, cuts the power, blows the door, drills the vault and carries four cash boxes of $10,000 in marked notes to a truck, against every officer on duty.",
      },
      {
        title: "The supply board",
        text: "A chalkboard shows three runs a day, picked from the quarry office, the fishing camp, the north outpost and the lighthouses. A run pays once a day.",
      },
      {
        title: "Goods that age",
        text: "Moonshine ages 8 hours in the still barn, apple juice 2 hours in the orchard and planks 4 hours in the lumber yard. Aging counts real time, offline included, and survives a restart.",
      },
      {
        title: "A new boat crate every week",
        text: "The Saturday boat leaves cigarettes, spirits, medicine, radios or watches. The north outpost buys the crate too, and you can sell part of one.",
      },
      {
        title: "Police tow truck and helicopter",
        text: "From Cadet, a Ural tow truck hooks a player's car and takes it to the impound for a $50 bonus. A Lieutenant with a pilot license draws a police helicopter at the hangar pad.",
      },
      {
        title: "Around the island",
        text: "New F2 rows past hour 25, voiced rumors from barkeepers, new Courier columns and four new handbook pages.",
      },
    ],
    fixed: [
      "The booking desk shows “Take the time” at once after the gang marks, not after a minute.",
      "The 24-hour bar after a recapture now survives a server restart.",
      "A rival who raises alone against a held pole is heard on the holder's gang radio.",
      "A turf pole's cloth shows the holding gang's flag, and changes when the pole is raised, lost or taken down, for everyone including players who join later.",
      "A prisoner serving at the compound wakes inside the compound after a restart.",
      "A restart no longer loses turf progress: a raise in progress finishes with the time it had left, and the day's street tax is kept.",
      "The compound's work hall now has dressed stations, a counter at the hatch and a commissary sign.",
    ],
    shots: [
      { id: "5662/numbered-coveralls-after", caption: "Numbered coveralls: the booking number on the chest, EVERON CORRECTIONS on the back." },
      { id: "5749/r5749-h28-hatch-served-after", caption: "A finished shift at the hatch in the compound's work hall." },
      { id: "5935/turf_war_meaux_held_by_a_1", caption: "The turf pole on the Meaux square, held by a gang." },
      { id: "5935/turf_war_chotain_held_by_a_2", caption: "The Chotain pole, with the church behind it." },
      { id: "5935/turf_war_levie_held_by_b_1", caption: "In Levie a rival gang holds the pole." },
    ],
  },
  {
    anchor: "release-0-4-0",
    title: "Life Framework 0.4.0 (alpha)",
    newHeading: "New in 0.4.0",
    tag: "0.4.0",
    label: "Release notes",
    intro:
      "0.4.0 gives crews something to do: a fuel station job for two, a bank heist for three, hideouts with perks, a prison break, a pilot license with a civilian helicopter, a carry ladder for the haul chains and a south outpost with a tobacco chain. Sounds and the prison break were checked by test players, not by a crowd. This is still an alpha, so a wipe can come with 24 hours' notice.",
    added: [
      {
        title: "Crew jobs",
        text: "Two or more can rob the fuel station together, with no police needed to start. The supermarket and general store have a crew safe, and the bank heist needs three from one gang and two police on duty.",
      },
      {
        title: "Hideouts",
        text: "Lease up to two for $300 a day. The still barn has a press, the farm compound a hidden garage, the bunker a big stash and the hilltop mast a radio relay. Each has a stash for members.",
      },
      {
        title: "House keys",
        text: "Lock and unlock a house at its sign, buy up to three spare keys at $50 each and change the locks.",
      },
      {
        title: "The prison break",
        text: "A gang can break a member out of the Saint-Philippe cell: ask Old Pascal, prepare for 10 minutes, blow the door and reach one of six getaway points. Officers can take escapees back to the cell.",
      },
      {
        title: "Carry and haul",
        text: "Pockets hold 2 sacks, a car 4, a pickup 6, a van 8 and a truck 16. Load by hand and sell a sack as its 10 pieces.",
      },
      {
        title: "Flying",
        text: "A $750 pilot license, a white and red civilian UH-1H for $14,000, landing only on marked pads in town and supply runs to the four lighthouses.",
      },
      {
        title: "The south outpost",
        text: "Marcel the trader sells smuggled goods and the heist mask. Grow tobacco, dry it, roll cartons at your hideout's press and sell them. A smuggler's crate lands at the south cove each Saturday.",
      },
      {
        title: "Around the island",
        text: "New F2 rows past hour 10, four handbook pages and a first Courier edition in a fresh world.",
      },
    ],
    fixed: [
      "The first ambulance draw no longer says “a vehicle stands in the bay” when nothing is there.",
      "The jail clock on the HUD is right at once when a prisoner rejoins.",
      "The arrival marker hides while you are downed, dead, cuffed or being arrested.",
      "Sold Everon cars take their hidden compartment again.",
      "A boat crate sells at the south outpost without a convoy run, and its mark stays through a relog.",
      "The Saint-Philippe supermarket's shelves start stocked in a fresh world.",
    ],
    shots: [
      { id: "heist-mask-chrome/heist-mask-worn-front-after", caption: "The heist mask, worn on the street." },
      { id: "5408/lease-board-after", caption: "A hideout's lease board." },
      { id: "5295/pilot-seat-after", caption: "The pilot's seat on the airfield apron." },
      { id: "5397/coal-run-1_sack_on_the_shoulder_at_the_coal_face", caption: "A sack of coal on the shoulder." },
      { id: "round-2026-11-30-new-b/boat_crate_close", caption: "The smuggler's crate on the south shore." },
      { id: "5368/courier-first-edition-after", caption: "The first Courier edition." },
    ],
  },
  {
    anchor: "release-0-3-0",
    title: "Life Framework 0.3.0 (alpha)",
    newHeading: "New in 0.3.0",
    tag: "0.3.0",
    label: "Release notes",
    intro:
      "0.3.0 adds iron, coal and lumber jobs, trucks and hauling, medic calls, a police booking desk, gangs and a north outpost. Shops now have goods on their shelves, the town lights up at night, and the pay order changed: police are the lowest paid and high-tier civilian trades pay the most. This is still an alpha, so a wipe can come with 24 hours' notice.",
    added: [
      {
        title: "Iron from mine to furnace",
        text: "Mine iron at Highstone hill, dig coal at the East Rise seam (it opens at Mining 4) and smelt two nuggets and one coal into an iron bar at the furnace on the east compound.",
      },
      {
        title: "Lumber",
        text: "Fell trees, saw the logs and sell planks and boards at the timber yard. Planks carry as bundles of four.",
      },
      {
        title: "Tools that wear",
        text: "Pickaxes, axes and rods come in three tiers and wear down with use. The hardware store's bench repairs and sharpens them for a fee.",
      },
      {
        title: "Levels and perks",
        text: "Each trade levels with a sound and a card that names what the level opens. At level 10 you pick a perk at the labor office. Your first shift of the day pays double experience for 30 minutes.",
      },
      {
        title: "Truck license and hauling",
        text: "The truck check costs $300: drive four gates in order. Licensed drivers can buy trucks at the truck yard and haul full loads of logs. At Hauling 10 the dock warehouse board offers export orders.",
      },
      {
        title: "Medic calls",
        text: "Clock in at the clinic and casualties appear around the island. Draw an ambulance, treat the patient or carry them to a clinic bed, and earn bonuses at clock-out.",
      },
      {
        title: "Police booking desk",
        text: "Cuff someone and book them at the station. The officer ticks the charges on a charge sheet and signs; the suspect pays the fine or takes the time. Jail tops out at 15 minutes, and officers can run a plate.",
      },
      {
        title: "Gangs and the north outpost",
        text: "Found a gang at the registry for $250, pick a flag and invite people by scroll. A gang radio costs $60 at the gun counter. The north outpost is a rebel camp with guards, a quartermaster and a chalk board.",
      },
      {
        title: "Homes and cars",
        text: "Buy a house at its For sale sign and get the key; the sign then reads SOLD. Every car you can buy now draws its license plate. A respray bay at the garage repaints your car for $150.",
      },
      {
        title: "Stocked shops and night lighting",
        text: "Shops show single items on their shelves. At 22:00 the street lamps, shop fronts and many interiors light up. New signs mark the respray bay, the labor office, the shift boards and the bus timetable.",
      },
      {
        title: "Voices and sounds",
        text: "The clerk, registrar, barkeepers and outpost people speak. The church bell rings at 07:00, a ship's horn sounds at 19:00 and a whistle starts the shift at the mine and the sawmill.",
      },
      {
        title: "A clearer first hour",
        text: "One card for your car at the garage, “Find steady work” after you sell your juice at the market, and a What next page in the welcome guide that sends you to F2.",
      },
    ],
    fixed: [
      "A desk job (miner, lumberjack, farmer) is kept after a restart and after you respawn.",
      "Paying out your last cash no longer freezes the screen.",
      "Ambulances can be drawn from the car pool again without an error.",
      "The felling prompt shows when you hold the axe.",
      "Messages no longer show a bracketed debug title such as “[INFO]”.",
      "Level refusals name the trade and the level you need.",
      "Shelf goods stay on the shelves when the town sweeps up loose items.",
      "The welcome guide no longer opens in the middle of a conversation.",
      "The jail's kitchen sink, laundry tub and yard broom, and the clinic's beds, now work for players who join a server.",
      "Truck rows on a car lot price list say they need the truck license.",
      "Revive and Load patient show up wherever a medic aims at the body.",
      "Many props that floated or sat in the grass were moved onto level ground.",
    ],
    shots: [
      { id: "3244/session-5-smelter-prompt-after", caption: "The smelter: two nuggets and one coal make a bar." },
      { id: "5144/truck-yard-sheet-after", caption: "The truck yard price list marks the trucks that need a truck license." },
      { id: "5155/revive-menu-open-after", caption: "A medic aiming at a downed player sees Revive first." },
      { id: "4978/camp-night-after", caption: "The north outpost at night, lit by lanterns and a fire." },
      { id: "sold-sign-board/sold_buyer_after_purchase", caption: "A SOLD sign beside the door of a house you bought." },
      { id: "5129/plates-s105-t601-after", caption: "Cars you buy now wear their license plates." },
      { id: "night-lamps-pub/bar-after", caption: "Inside the pub at night, with the lights on." },
      { id: "5124/market-find-steady-work-after", caption: "After a sale at the market, a card points you to steady work." },
      { id: "gun-counter-overlay/gun-counter-list", caption: "The gun counter list, with the firearm permit first." },
    ],
  },
  {
    anchor: "build-6",
    title: "Playtest M2, build 6",
    newHeading: "New in build 6",
    tag: "playtest-m2-6",
    label: "Playtest build",
    download: true,
    intro:
      "Build 6 adds a bank vault you can open, a fuel station robbery, a market under red canopies and a lot of new objects in your hands. Download it from the playtest page; your launcher tells you when the server is on a newer build than yours.",
    added: [
      {
        title: "A strong room behind the bank",
        text: "The bank now has a vault with a heavy round door that swings open and shut. The front matches the bank's light plaster, with a corrugated hood and a caged lamp over the door, and the open door stands clear of the drainpipe.",
      },
      {
        title: "Rob the fuel station",
        text: "Walk up to the clerk with a weapon out and talk to them to start a robbery. Keep the clerk covered and stay near the till. The robbery stops if you leave, put the weapon away, go down, or the police arrive.",
      },
      {
        title: "An alarm for each robbery",
        text: "The bank vault rings a loud bell you hear across the street, the fuel till a shrill pulsing alarm, the store till a slow buzzer, and the cash van honks. The armory uses the bank bell, and crimes with no kind keep the old siren. Nobody on duty makes the alarm louder and longer.",
      },
      {
        title: "People dressed for the job",
        text: "Townspeople now wear what suits their work: the farmer in work clothes, the police in uniform, the fuel clerk behind the till. Press F to talk to them.",
      },
      {
        title: "A market under cover",
        text: "Five stalls now stand on the cobbles, each under a red cloth canopy on four wooden posts, with chalk price boards, sacks, a handcart and a delivery van. The juicer is still on one of the tables.",
      },
      {
        title: "The police case board",
        text: "The police now have a case board for the cases they are working.",
      },
      {
        title: "The taser works on people in town",
        text: "The taser now brings townspeople down.",
      },
      {
        title: "The ambulance siren",
        text: "The ambulance now has a siren.",
      },
      {
        title: "A practice patient for solo medics",
        text: "A medic playing alone now has a practice patient to treat.",
      },
      {
        title: "Cuffing you can watch",
        text: "The cuffs open in the officer's hand, click shut, then go on the suspect.",
      },
      {
        title: "The bank teller is inside now",
        text: "The teller stands behind the lobby counter inside the bank. The outside counters keep only their sound emitters.",
      },
      {
        title: "New 3D models",
        text: "These items now have their own models in your hands and on the ground: handcuffs, taser, spike strip, strongbox, lockpick, pager, evidence marker, money bag, juicer, and ore and ingots. The handcuffs, taser and spike strip were rebuilt with more detail. New this build: a cement bag, a police scanner, a post parcel, a moonshine still, a smelter furnace and a dispatch console.",
      },
      {
        title: "Printed paperwork",
        text: "The fine ticket, till receipt, hospital bill, sentence slip and R-89 ID card are now printed forms, with a photo box, stamps and seals. They lie flat on the ground and sit in your hand.",
      },
      {
        title: "Ore that reads as rock",
        text: "Iron, copper and gold rocks now look like stone, with the ore only in the cracks and thin veins.",
      },
      {
        title: "A placement preview for the spike strip",
        text: "In dev-tools worlds only, an officer who selects Deploy on a folded strip sees a ghost where it will lie: blue when the server will accept it, red when not. Deploy now also refuses a strip on top of another, under a car or against a post, saying something is in the way.",
      },
    ],
    fixed: [
      "Cash now looks like money in your hands and on the ground.",
      "The car HUD is fixed.",
      "The store counter is fixed.",
      "Parcels are fixed.",
      "Townspeople wear boots from the right equipment slot.",
      "The inventory no longer flashes when you split or merge a stack.",
      "The fuel counter, till and clerk no longer clip through the floor or the window wall.",
      "Cars you buy stay parked on a slope instead of rolling away.",
      "The vehicle, weapon and action HUD slots are back.",
      "Held items sit in your fist the right way up.",
      "The back room door says what knocking does and shows when it is shut, and the general store points to it.",
    ],
    shots: [
      { id: "bank-vault-interior/vault-open-after", caption: "The vault door at the side of the bank, swung open." },
      { id: "polish-vault-market/bank-roadmap-bank-vault-after", caption: "The vault door closed, seen from the front." },
      { id: "polish-vault-market/vault-inside-after", caption: "Inside the vault: the steel room, the deposit boxes and the ceiling lights." },
      { id: "polish-vault-market/market-ob180-after", caption: "The market on the square, seen from above." },
      { id: "market-canopies/eye-level-after", caption: "The five market stalls, each under a red cloth canopy on four posts." },
      { id: "924/juicer-closeup-after", caption: "The new juicer on a market table." },
      { id: "npc-outfits/talk-after", caption: "Press F to talk to the farmer, who is dressed for the job." },
      { id: "925/cash-van-box-after", caption: "The new strongbox beside the cash van, with an evidence marker on the grass." },
      { id: "664/cuffs-hand-after", caption: "The handcuffs, held in the officer's fist." },
      { id: "ore-rocks-natural/gold-after", caption: "Ore rocks at the quarry, with a gold vein through the stone." },
      { id: "asset-batch2/cement-after", caption: "The cement bag on the quarry table: kraft paper with dark stencil type." },
      { id: "paper-items-print/ground-after", caption: "The printed forms and the R-89 ID card, lying on the ground." },
      { id: "asset-batch3/furnace-after", caption: "The smelter furnace at the quarry." },
      { id: "asset-batch3/console-after", caption: "The dispatch console on its desk." },
      { id: "928/ghost-valid-after", caption: "The spike strip preview, blue where the server will accept it (dev tools)." },
    ],
  },
];

const SIZES = "(min-width: 1024px) 380px, (min-width: 640px) 50vw, 100vw";

const News = () => (
  <>
    <PageHeader kicker="News" title="What is new in each release">
      <p>
        A plain list of what changed for players in each release and playtest build, newest first. Every merged change is in the{" "}
        <Link to="/devlog" className="link">devlog</Link>.
      </p>
    </PageHeader>
    {ENTRIES.map((e) => (
      <Section
        key={e.tag}
        id={e.anchor}
        kicker={e.label}
        title={e.title}
        aside={
          e.download ? (
            <a href={PLAYTEST_DOWNLOAD_URL} className="btn btn-download" download>
              Download the playtest
            </a>
          ) : (
            <a href="/manual/" className="btn btn-ghost">
              Player manual
            </a>
          )
        }
      >
        <p className="max-w-3xl">{e.intro}</p>

        <h3 className="heading mt-10 mb-4">{e.newHeading}</h3>
        <ul className="grid gap-x-10 gap-y-6 md:grid-cols-2 max-w-6xl">
          {e.added.map((a) => (
            <li key={a.title}>
              <h4 className="font-semibold">{a.title}</h4>
              <p className="mt-1">{a.text}</p>
            </li>
          ))}
        </ul>

        <h3 className="heading mt-10 mb-4">Fixed</h3>
        <ul className="list-disc pl-5 space-y-1.5 max-w-3xl">
          {e.fixed.map((f) => (
            <li key={f}>{f}</li>
          ))}
        </ul>

        <h3 className="heading mt-10 mb-4">In the game</h3>
        <div className="grid gap-x-6 gap-y-10 sm:grid-cols-2 lg:grid-cols-3">
          {e.shots.map((p, i) => {
            const base = `/gallery/${p.id}`;
            return (
              <figure key={p.id} className="photo">
                <img
                  src={`${base}-1280.webp`}
                  srcSet={`${base}-640.webp 640w, ${base}-1280.webp 1280w`}
                  sizes={SIZES}
                  width={1280}
                  height={720}
                  alt={p.caption}
                  loading={i < 3 ? "eager" : "lazy"}
                  decoding="async"
                  className="aspect-video w-full object-cover"
                />
                <figcaption>{p.caption}</figcaption>
              </figure>
            );
          })}
        </div>
      </Section>
    ))}
    <div className="wrap pb-16 flex flex-wrap gap-x-8 gap-y-3">
      <GoLink to="/playtest">Download and install</GoLink>
      <GoLink to="/gallery">Gallery</GoLink>
      <GoLink to="/features">What each system does</GoLink>
    </div>
  </>
);

export default News;
