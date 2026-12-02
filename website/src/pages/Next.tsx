import { GoLink, PageHeader, Section, Stamp } from "@/components/ui";
import { DISCORD_URL, blob } from "@/lib/content";
import { RELEASE_040_LIVE } from "@/lib/preview";

// The 0.4.0 "coming next" page, written from docs/releases/0.4.0-notes.md (draft, release card #5279). It is hidden
// until the release (src/lib/preview.ts). Every line is a system merged on main; the "Not yet played live" list
// repeats the notes' known issues. Pictures are captures already committed under public/docs-images/. A picture whose
// source is 1280 wide or more gets a 640 and a 1280 file from scripts/gallery.mjs; a smaller one only the 640.
type Shot = {
  file: string; // path under docs-images, no extension
  ext: string;
  w: number;
  h: number;
  alt: string; // also the caption
  sheet?: boolean; // a survey sheet of several views: shown full width
};
type Chapter = {
  id: string;
  title: string;
  lede: string;
  points: { head: string; text: string }[];
  shots: Shot[];
};

const CHAPTERS: Chapter[] = [
  {
    id: "crew",
    title: "A crew of its own",
    lede: "Crime now has a first rung for two or three friends, and a top rung that needs a full crew.",
    points: [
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
    shots: [
      { file: "5219/crew-till-after", ext: "png", w: 838, h: 447, alt: "The crew till on the Saint-Philippe fuel station counter." },
      { file: "5222/place-saint-philippe-fuel-interior-after", ext: "png", w: 838, h: 447, alt: "Inside the Saint-Philippe fuel station, behind the counter." },
      { file: "round-2026-11-30-new-a/safe-hold", ext: "png", w: 1280, h: 720, alt: "Holding the supermarket safe." },
      { file: "heist-mask-chrome/heist-mask-worn-front-after", ext: "jpg", w: 1280, h: 720, alt: "The heist mask worn on the street, from the front." },
      { file: "heist-mask-chrome/heist-mask-worn-three-quarter-after", ext: "jpg", w: 1280, h: 720, alt: "The heist mask worn, from three quarters." },
      { file: "round-2026-11-30-new-a2/mask-worn-officer-view", ext: "png", w: 1280, h: 720, alt: "A player wearing the heist mask, seen from another player's side." },
    ],
  },
  {
    id: "hideouts",
    title: "Hideouts",
    lede: "A gang can lease a base of its own. Each of the four has one perk.",
    points: [
      {
        head: "The lease",
        text: "Up to two hideouts per gang. The lease board takes $300 for the first day from the gang fund and $300 more each day. Two unpaid days in a row end the lease.",
      },
      { head: "Still barn", text: "Has a press for the tobacco chain." },
      { head: "Farm compound", text: "A hidden garage keeps one gang car, kept across restarts." },
      { head: "Bunker", text: "A stash three times the base size." },
      { head: "Hilltop mast", text: "A radio relay that doubles the range of your gang's radios." },
      {
        head: "House keys",
        text: "A house owner locks and unlocks at the house sign, buys up to three spare keys at $50 each, and can change the locks.",
      },
    ],
    shots: [
      { file: "5408/lease-board-after", ext: "jpg", w: 1280, h: 720, alt: "The lease board on a hideout wall." },
      { file: "5408/lease-paper-after", ext: "jpg", w: 1280, h: 720, alt: "The lease paper, with the rent and the terms." },
      { file: "5322/contact-hilltopmast-after", ext: "png", w: 838, h: 447, alt: "The hilltop mast and its hut." },
      { file: "5322/contact-hilltopmast-interior-after", ext: "png", w: 838, h: 447, alt: "Inside the hilltop mast hut." },
      { file: "5307/contact-stillbarn-after", ext: "jpg", w: 1920, h: 1459, alt: "Survey sheet of the still barn, outside and in.", sheet: true },
      { file: "5307/contact-farmcompound-after", ext: "jpg", w: 1920, h: 1459, alt: "Survey sheet of the farm compound, outside and in.", sheet: true },
      { file: "5310/contact-bunker-after", ext: "jpg", w: 1920, h: 877, alt: "Survey sheet of the bunker.", sheet: true },
    ],
  },
  {
    id: "bars",
    title: "Behind bars",
    lede: "Jail has a way out now, and a cost for the officers who let it happen.",
    points: [
      {
        head: "Ask Old Pascal",
        text: "A free gang member asks Old Pascal at the Saint-Philippe bar what is missing, and starts the job when nothing is. It needs a prisoner with at least five minutes left and police on duty.",
      },
      {
        head: "Four phases",
        text: "Prep for 10 minutes, a 90-second escape with two charges on the door, a 15-minute extraction, then the outcome. One break on the island at a time.",
      },
      {
        head: "Six getaway points",
        text: "The car waits at one of six places. Officers see every escapee on the pager and can take them back to the cell for a $50 bonus.",
      },
      {
        head: "Prison clothes",
        text: "At booking you wear an olive coverall and your clothes go into a property bag. A normal release gives it all back. An escapee keeps the coverall.",
      },
    ],
    shots: [
      { file: "5328/bar-outside-after", ext: "png", w: 838, h: 447, alt: "The Saint-Philippe bar from the street." },
      { file: "5328/bar-interior-after", ext: "png", w: 838, h: 447, alt: "Old Pascal inside the bar." },
      { file: "5328/jail-cell-phone-wall-closeup-after", ext: "png", w: 838, h: 447, alt: "The phone on the cell wall, above the sink." },
      { file: "5331/prison-coverall-worn-sheet", ext: "jpg", w: 1920, h: 877, alt: "The prison coverall worn, front and back.", sheet: true },
      { file: "5328/place-prison-break-meaux-farm-track-after", ext: "png", w: 838, h: 447, alt: "Getaway point: Meaux farm track." },
      { file: "5328/place-prison-break-airfield-pulloff-after", ext: "png", w: 838, h: 447, alt: "Getaway point: the airfield pull-off." },
      { file: "5328/place-prison-break-stillbarn-track-after", ext: "png", w: 838, h: 447, alt: "Getaway point: the still barn track." },
      { file: "5328/place-prison-break-powerplant-pulloff-after", ext: "png", w: 838, h: 447, alt: "Getaway point: the power plant pull-off." },
      { file: "5328/place-prison-break-crabapple-ramp-after", ext: "png", w: 838, h: 447, alt: "Getaway point: Crabapple ramp." },
      { file: "5328/place-prison-break-highstone-pulloff-after", ext: "png", w: 838, h: 447, alt: "Getaway point: the Highstone pull-off." },
    ],
  },
  {
    id: "wings",
    title: "Wings and wheels",
    lede: "How much you carry now decides which vehicle suits which job, and the airfield opens.",
    points: [
      {
        head: "Carry ladder",
        text: "Pockets hold 2 sacks. A car holds 4, a pickup 6, a van 8, a truck 16 and a helicopter 4. Coal pays best by pickup, iron by van and lumber by truck.",
      },
      {
        head: "Load by hand",
        text: "Fill a sack at the rock, drag it into a vehicle or use Load into the trunk, and take it out at the other end.",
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
        head: "Pads in town",
        text: "Inside a town's safe zone a helicopter must land within 20 m of a marked pad.",
      },
    ],
    shots: [
      { file: "5397/coal-run-1_sack_on_the_shoulder_at_the_coal_face", ext: "png", w: 1280, h: 720, alt: "A sack of coal on the shoulder at the coal face." },
      { file: "5397/coal-run-2_loaded_trunk_ui", ext: "png", w: 1280, h: 720, alt: "A sack loaded into the trunk of a car." },
      { file: "5397/coal-run-4_the_sale", ext: "png", w: 1280, h: 720, alt: "Selling the coal at the coal buyer." },
      { file: "5286/hangar-desk-after", ext: "png", w: 838, h: 447, alt: "The helicopter desk at the airfield hangar." },
      { file: "5373/flight-sheet-q1-after", ext: "png", w: 1280, h: 720, alt: "The pilot license written sheet, question 1 of 5." },
      { file: "5373/flight-sheet-q4-after", ext: "png", w: 1280, h: 720, alt: "The written sheet, question 4 of 5." },
      { file: "5295/pilot-seat-after", ext: "png", w: 1280, h: 720, alt: "The view from the pilot's seat on the airfield apron." },
      { file: "5295/trainer-on-pad-after", ext: "png", w: 1280, h: 720, alt: "The trainer helicopter on its pad, with the flight school prompt." },
      { file: "5294/airfield-desk-after", ext: "jpg", w: 1920, h: 586, alt: "Survey sheet of the flight school desk.", sheet: true },
      { file: "5294/airfield-hangar-after", ext: "jpg", w: 1920, h: 877, alt: "Survey sheet of the airfield hangar.", sheet: true },
      { file: "5294/airfield-apron-after", ext: "jpg", w: 1920, h: 1459, alt: "Survey sheet of the airfield apron and landing pads.", sheet: true },
    ],
  },
  {
    id: "south",
    title: "South and smoke",
    lede: "A camp on the south shore sells what the island does not, and a new chain runs from seed to carton.",
    points: [
      {
        head: "The south outpost",
        text: "A barn camp with Marcel the trader, two guards and a safe circle. Nothing above a pistol (an M9 at $600), plus the gang radio, jeans, leaf seeds and the heist mask.",
      },
      {
        head: "The tobacco chain",
        text: "Plant leaf seeds on free ground or in a hidden clearing. Dry eight leaves at a rack for 15 minutes, then roll four into a carton at your hideout's press.",
      },
      {
        head: "Selling",
        text: "The south outpost pays $190 a carton and the north outpost $175, at underworld tier 2. A watchdog farmer who sees a plot calls it in.",
      },
      {
        head: "The weekly boat",
        text: "On Saturday at 19:00 UK time a smuggler's crate lands at the south cove for two hours. Haul it to the south outpost buyer.",
      },
    ],
    shots: [
      { file: "5260/place-outpost-south-camp-after", ext: "png", w: 838, h: 447, alt: "The south outpost barn camp." },
      { file: "round-2026-11-30-new-a/mask-marcel-rows", ext: "png", w: 1280, h: 720, alt: "Marcel the trader at the south outpost, with a purchase prompt." },
      { file: "5289/leaf-clearing-1-wide-after", ext: "png", w: 838, h: 447, alt: "A hidden clearing in the pines where leaf grows." },
      { file: "5289/leaf-clearing-2-farmer-after", ext: "png", w: 838, h: 447, alt: "A watchdog farmer standing in a second clearing." },
      { file: "5287/place-boat-contact-south-cove-after", ext: "png", w: 838, h: 447, alt: "The south cove, where the boat lands." },
      { file: "round-2026-11-30-new-b/boat_crate_close", ext: "png", w: 1280, h: 720, alt: "The smuggler's crate on the shore." },
      { file: "round-2026-11-30-new-b/pirate_toast", ext: "png", w: 1280, h: 720, alt: "The pirate radio line near the north outpost." },
    ],
  },
  {
    id: "island",
    title: "Around the island",
    lede: "Smaller things that make the first ten hours easier to read.",
    points: [
      {
        head: "The Courier",
        text: "A fresh world prints a first edition listing the shops open to newcomers. Later editions report a prison break, a crew robbery, a hideout lease and contraband found.",
      },
      {
        head: "Miners' supply",
        text: "A counter beside the Highstone sign sells pickaxes in three tiers ($150, $600 and $1,800).",
      },
      {
        head: "F2 past hour 10",
        text: "Four more rows once any trade reaches level 10: the crew job, the still barn lease, the south outpost and the pilot license.",
      },
      {
        head: "First-hour pay",
        text: "Apple picking now pays about $380 an hour and fishing about $399, above the police entry rung.",
      },
    ],
    shots: [
      { file: "5368/courier-first-edition-after", ext: "png", w: 1280, h: 720, alt: "The first edition of The Everon Courier." },
      { file: "5199/mine-counter-after", ext: "png", w: 838, h: 447, alt: "The miners' supply counter beside the Highstone sign." },
    ],
  },
];

const NOT_YET = [
  "Sounds and voices (Old Pascal, the getaway driver, the police radio, the flight instructor, the clerk, the south outpost people, the pirate radio and the hideout sounds) were checked in logs, not by ear.",
  "The prison break passed a two-client proof. Nobody has run one with real police, a real crew and a drive to all six getaway points.",
  "The check flight and the first flight to a hangar landing were proven with the test harness, not by a person at the keys.",
  "The weekly boat window ran on a set clock. The first real Saturday is the real test.",
  "Furniture storage, washing marked notes into clean cash and the Courier's newcomer story were not played to the end.",
  "Nothing was tested for a full ten to 25 hours by a person.",
];

const base = (s: Shot) => `/gallery/${s.file}`;

function Picture({ shot }: { shot: Shot }) {
  const big = shot.w >= 1280;
  const src = `${base(shot)}-${big ? 1280 : 640}.webp`;
  const srcSet = big ? `${base(shot)}-640.webp 640w, ${base(shot)}-1280.webp 1280w` : undefined;
  return (
    <figure className={`photo ${shot.sheet ? "sm:col-span-2 lg:col-span-3" : ""}`}>
      <a href={`/docs-images/${shot.file}.${shot.ext}`} aria-label={`Open the full size picture: ${shot.alt}`}>
        <img
          src={src}
          srcSet={srcSet}
          sizes={shot.sheet ? "(min-width: 1024px) 960px, 100vw" : "(min-width: 1024px) 320px, (min-width: 640px) 50vw, 100vw"}
          width={shot.w}
          height={shot.h}
          alt={shot.alt}
          loading="lazy"
          decoding="async"
          className="h-auto"
        />
      </a>
      <figcaption>{shot.alt}</figcaption>
    </figure>
  );
}

const Next = () => (
  <>
    <PageHeader kicker="Coming in 0.4.0" title="The next alpha build, in pictures">
      {!RELEASE_040_LIVE && (
        <p>
          <Stamp tone="ink">Preview. Not released.</Stamp>
        </p>
      )}
      <p>
        0.4.0 is for hours 10 to 25: crew jobs and hideouts, a prison break, a pilot license with a civilian helicopter, a carry ladder for the
        haul chains, and a south outpost with a tobacco chain. Every system here is merged. The release notes are still a draft, and the
        build has not been played live end to end.
      </p>
      <p className="text-[1rem] muted">
        {CHAPTERS.map((c, i) => (
          <span key={c.id}>
            {i > 0 && " · "}
            <a href={`#${c.id}`} className="link">{c.title}</a>
          </span>
        ))}
        {" · "}
        <a href="#not-yet" className="link">Not yet played live</a>
      </p>
    </PageHeader>

    {CHAPTERS.map((c) => (
      <Section key={c.id} id={c.id} kicker="0.4.0" title={c.title}>
        <p className="lede muted mb-8 max-w-3xl">{c.lede}</p>
        <div className="grid gap-4 sm:grid-cols-2 lg:grid-cols-3 mb-10">
          {c.shots
            .filter((s) => !s.sheet)
            .map((s) => (
              <Picture key={s.file} shot={s} />
            ))}
        </div>
        {c.shots.some((s) => s.sheet) && (
          <details className="mb-10">
            <summary className="cursor-pointer font-semibold">Survey sheets ({c.shots.filter((s) => s.sheet).length}): every angle of the places</summary>
            <div className="grid gap-4 mt-4">
              {c.shots
                .filter((s) => s.sheet)
                .map((s) => (
                  <Picture key={s.file} shot={s} />
                ))}
            </div>
          </details>
        )}
        <dl className="border-t-2 border-ink">
          {c.points.map((p) => (
            <div key={p.head} className="grid gap-x-6 gap-y-1 py-3 border-b border-rule md:grid-cols-[10rem_1fr]">
              <dt className="font-semibold">{p.head}</dt>
              <dd>{p.text}</dd>
            </div>
          ))}
        </dl>
      </Section>
    ))}

    <Section id="not-yet" kicker="Known gaps" title="Not yet played live" aside={<Stamp tone="ink">Alpha</Stamp>}>
      <ul className="grid gap-2 mb-8 max-w-3xl list-disc pl-5">
        {NOT_YET.map((n) => (
          <li key={n}>{n}</li>
        ))}
      </ul>
      <p className="max-w-3xl mb-8">
        This is still an alpha server. A save may be wiped, with 24 hours' notice. Tell us what broke in #playtest-feedback on Discord: where
        you were, what you did, what you expected.
      </p>
      <div className="flex flex-wrap gap-x-8 gap-y-3">
        <GoLink to={DISCORD_URL}>Life Framework Discord</GoLink>
        <GoLink to="/alpha">Join the alpha</GoLink>
        <GoLink to={blob("docs/releases/0.4.0-notes.md")}>Draft release notes</GoLink>
        <GoLink to="/features">Features</GoLink>
      </div>
    </Section>
  </>
);

export default Next;
