import { Link } from "react-router-dom";
import { Arrow, DiscordIcon, GitHubIcon } from "@/components/icons";
import { Figure, GoLink, Section, Stamp } from "@/components/ui";
import {
  DISCORD_URL,
  REPO_URL,
  blob,
  githubData,
  issuesUrl,
  CORE_VS_PACK_URL,
  still,
} from "@/lib/content";
import { shotAttrs, type Shot } from "@/lib/shots";

type Place = { id: string; title: string; body: string; shot: Shot };

// What a player can do on the island today. Each card links to its section on the Features page; every number is
// in docs/releases/*-notes.md. Pictures are in content/gallery.json.
const island: Place[] = [
  {
    id: "prison",
    title: "Do time, or break out",
    body: "Long sentences go to the Everon Correctional Center. Prisoners wear a numbered coverall, work for time off and spend commissary tokens. A gang can break a member out of the cell or the compound.",
    shot: { file: "5662/numbered-coveralls-after", alt: "Numbered orange coveralls, with EVERON CORRECTIONS across the back." },
  },
  {
    id: "turf",
    title: "Hold a village",
    body: "Six villages, six poles. Raise one with your gang, collect street tax, and expect the police to take your flag down.",
    shot: { file: "5935/turf_war_meaux_held_by_a_1", alt: "The turf pole on the Meaux square." },
  },
  {
    id: "reserve",
    title: "Rob the reserve depot",
    body: "A crew of four cuts the power, blows the door, drills the vault and runs four cash boxes to a truck, with every officer on duty after them.",
    shot: { file: "5712/place-reserve-depot-vault-after", alt: "The reserve depot from the road.", small: true },
  },
  {
    id: "hideouts",
    title: "Run a crew",
    body: "Lease a hideout with a perk, keep a members' stash, rob a fuel station with a friend or a bank with three.",
    shot: { file: "5408/lease-board-after", alt: "The lease board on a hideout wall." },
  },
  {
    id: "supply",
    title: "Make a living",
    body: "Mine, cut, smelt and haul. Check the daily supply board, age your moonshine and juice, and meet the Saturday boat.",
    shot: { file: "5719/supply-board-after", alt: "The supply board on the square.", small: true },
  },
  {
    id: "wings",
    title: "Learn to fly",
    body: "Earn a pilot license, buy a helicopter and land on marked pads. A Lieutenant draws the police one.",
    shot: { file: "5295/pilot-seat-after", alt: "The view from the pilot's seat on the airfield apron." },
  },
];

const releases = [
  { v: "0.5.0", name: "A contested island", text: "Prison, turf, the reserve depot, aging goods, a tow truck. Built. The notes stay a draft until the release candidate is replayed." },
  { v: "0.4.0", name: "Crews and the air", text: "Crew jobs, hideouts, the prison break, a pilot license, a carry ladder and the south outpost." },
  { v: "0.3.0", name: "Jobs and a living town", text: "Mining, logging, trucks, the booking desk, gangs, homes and a town that lights up at night." },
];

const different = [
  {
    n: "01",
    title: "Native, immersive, polished",
    body: "Feedback comes from the world: an item changing hands, a sound, a door that opens. A harness walks the street as a player and takes screenshots, so nothing counts as done until it plays.",
    more: { label: "The in-world rule", to: "/decisions#in-world-first" },
  },
  {
    n: "02",
    title: "AI-first tooling",
    body: "One rulebook for people and agents, issues written as ready-to-take scopes, a test suite that boots the game in about ten seconds, and one command that checks, builds, and opens your pull request. Bring your own AI agent; the repo is set up for it.",
    more: { label: "How a change ships", to: "/contribute" },
  },
  {
    n: "03",
    title: "A framework with a flagship",
    body: "The systems are the product. Any server can run them and tune them in config. Our own 1989 Everon server is the proof that they play. The two ship as separate addons, so a modern setting can run on the same core.",
    more: { label: "Framework vs flagship", to: "/#layers" },
  },
];

const layers = [
  {
    kicker: "What any server can run",
    name: "Life Framework, the core",
    body: "The systems: economy, jobs, crime, police, ownership, persistence, the UI kit, and the tests. It holds no 1989 copy and no Everon place names, so another setting can run on it.",
    items: ["What a player can do: earn, bank, buy, steal, arrest, own", "What survives a server restart", "Which values an owner can set in config"],
    folder: "LifeFramework",
  },
  {
    kicker: "What our server is",
    name: "Everon 1989, the flagship pack and server",
    body: "The content, shipped as a second Workshop addon, and the public server we run on it. It depends on the core; the core never depends on it.",
    items: ["The places, names, and signs", "Prices, jobs, and the vehicle catalogue", "The period look and the story"],
    folder: "LF_Everon1989",
  },
];

const skills = ["Enforce Script", "Mapping and world building", "UI", "3D models and art", "Sound", "Testing", "Docs"];

const Home = () => {
  const goodFirst = githubData.goodFirst.length;

  return (
    <>
      {/* Hero */}
      <div className="band border-b-2 border-ink">
        <div className="wrap pt-10 pb-14 md:pt-16 md:pb-20 grid gap-10 lg:grid-cols-[1.3fr_1fr] lg:items-center">
          <div>
            <img src="/brand/logo.svg" alt="" width={112} height={112} decoding="async" {...{ fetchpriority: "low" }} className="w-16 h-16 md:w-20 md:h-20 mb-5" />
            <p className="kicker mb-4">Open-source life and roleplay for Arma Reforger</p>
            <h1 className="font-display font-bold uppercase leading-[0.95] text-[clamp(2.5rem,6vw,4.25rem)] [text-wrap:balance]">
              Live on Everon, 1989
            </h1>
            <p className="lede mt-5">
              A whole island to make a living on, or to take apart. Real cash, keys in your pocket and a fine on paper, with crews, police,
              medics, a prison and turf to fight over. Inspired by Altis Life, built in the world instead of menus.
            </p>
            <div className="mt-6 flex flex-col sm:flex-row flex-wrap gap-x-3 gap-y-4">
              <a href={DISCORD_URL} className="btn btn-big btn-discord">
                <DiscordIcon className="w-7 h-7 shrink-0" /> Join our Discord
              </a>
              <a href="/manual/" className="btn btn-big btn-primary">
                Read the player manual <Arrow />
              </a>
            </div>
            <p className="mt-4 text-[0.9375rem] muted max-w-xl">
              The Discord is where sessions are announced and where you ask for the alpha server password. The manual is the way in:
              the first ten minutes, every job, and the crime, prison and turf rules.
            </p>
            <p className="mt-6 flex flex-wrap gap-x-6 gap-y-2">
              <Link to="/playtest" className="inline-flex items-center gap-2 font-mono text-[0.8125rem] uppercase tracking-[0.06em] link">
                How to play <Arrow />
              </Link>
              <Link to="/features" className="inline-flex items-center gap-2 font-mono text-[0.8125rem] uppercase tracking-[0.06em] link">
                What is built <Arrow />
              </Link>
              <Link to="/contribute" className="inline-flex items-center gap-2 font-mono text-[0.8125rem] uppercase tracking-[0.06em] link">
                Start contributing <Arrow />
              </Link>
              <a href={REPO_URL} className="inline-flex items-center gap-2 font-mono text-[0.8125rem] uppercase tracking-[0.06em] link">
                <GitHubIcon className="w-4 h-4" /> The code on GitHub, MIT
              </a>
            </p>
          </div>
          <Figure still={still("spawn-square")} eager sizes="(min-width: 1024px) 540px, 100vw" />
        </div>
      </div>

      {/* The island today */}
      <Section id="building" kicker="The island today" title="Pick a life on Everon">
        <p className="lede muted mb-12 max-w-3xl">
          Everything here is built and has been run on the island by test players. Nobody has yet played the newest parts with a full
          crew, and the features page lists what is still rough. Every picture is a capture from the game.
        </p>
        <ul className="grid gap-10 md:grid-cols-2 lg:grid-cols-3">
          {island.map((b) => {
            const a = shotAttrs(b.shot);
            return (
              <li key={b.id} className="flex flex-col">
                <figure className="photo mb-4">
                  <img
                    src={a.src}
                    srcSet={a.srcSet}
                    sizes="(min-width: 1024px) 33vw, (min-width: 768px) 50vw, 100vw"
                    width={1280}
                    height={720}
                    alt={b.shot.alt}
                    loading="lazy"
                    decoding="async"
                    className="aspect-video w-full object-cover"
                  />
                </figure>
                <h3 className="display-3 mb-2">{b.title}</h3>
                <p className="text-[0.9875rem] muted flex-1">{b.body}</p>
                <p className="mt-3">
                  <GoLink to={`/features#${b.id}`}>How it works</GoLink>
                </p>
              </li>
            );
          })}
        </ul>
        <p className="mt-10 flex flex-wrap gap-x-6 gap-y-2">
          <GoLink to="/features">All the features</GoLink>
          <GoLink to="/gallery">The gallery</GoLink>
          <GoLink to="/news">The release notes</GoLink>
        </p>
      </Section>

      {/* Why it's different */}
      <Section id="different" kicker="Why it's different" title="Built for the next era">
        <p className="lede muted mb-12">
          Altis Life showed what a life server on Arma can be: a town, a job, a police car, and a decade of stories. We keep that idea
          and change how it is built.
        </p>
        <ol className="grid gap-10 md:grid-cols-3">
          {different.map((r) => (
            <li key={r.n} className="flex flex-col">
              <span className="font-mono text-sm text-stamp" aria-hidden="true">
                {r.n}
              </span>
              <h3 className="display-3 mt-2 mb-3">{r.title}</h3>
              <p className="text-[0.9875rem] muted flex-1">{r.body}</p>
              <p className="mt-4">
                <GoLink to={r.more.to}>{r.more.label}</GoLink>
              </p>
            </li>
          ))}
        </ol>
        <p className="mt-12 text-sm muted max-w-prose">
          Altis Life is the classic Arma 3 life mode. We are not affiliated with it and use none of its code or assets.
        </p>
      </Section>

      {/* Framework vs flagship */}
      <Section id="layers" kicker="Framework vs flagship" title="Two things, kept apart">
        <p className="lede muted mb-10 max-w-3xl">
          The core decides what the game can do. The pack decides what this server is. When you add something, ask which of the two
          it belongs to.
        </p>
        <div className="grid gap-6 md:grid-cols-2">
          {layers.map((l) => (
            <article key={l.name} className="sheet p-6 md:p-8 flex flex-col">
              <p className="kicker">{l.kicker}</p>
              <h3 className="display-3 mt-1">{l.name}</h3>
              <p className="mt-3 muted">{l.body}</p>
              <p className="kicker mt-6 mb-2">It decides</p>
              <ul className="border-t border-rule text-[0.9375rem] flex-1">
                {l.items.map((i) => (
                  <li key={i} className="py-2 border-b border-rule">
                    {i}
                  </li>
                ))}
              </ul>
              <p className="mt-5 font-mono text-[0.8125rem] text-ink-2">{l.folder}</p>
            </article>
          ))}
        </div>
        <p className="mt-8 max-w-prose muted">
          They are two addons: the core in <code>addons/LifeFramework/</code> and the 1989 content in <code>addons/LF_Everon1989/</code>.
          An owner sets prices, jobs, crimes, and the rest in one <code>config.json</code> without forking.
        </p>
        <p className="mt-4 flex flex-wrap gap-x-6 gap-y-2">
          <GoLink to={CORE_VS_PACK_URL}>Core vs pack</GoLink>
          <GoLink to="/docs/roadmap-m3-outline">The M3 outline</GoLink>
          <GoLink to="/servers">For server owners</GoLink>
        </p>
      </Section>

      {/* Where we are */}
      <Section id="status" kicker="Where we are" title="Three releases built, an alpha server to play them on">
        <div className="sheet p-5 md:p-8">
          <div className="grid gap-8 lg:grid-cols-[1.1fr_1fr]">
            <div>
              <p className="muted">
                The core and the Everon 1989 pack are on the Arma Reforger Workshop, and the flagship server runs in alpha sessions
                announced on Discord. Each release below is built and checked by test players. A release reaches the server when it is
                published, so ask on Discord which one is running. A save can be wiped, always with 24 hours' notice.
              </p>
              <p className="mt-4">
                <strong>Now:</strong> the whole island playable and polished, every place and interaction, before anything new.
              </p>
              <p className="mt-4 flex flex-wrap gap-x-6 gap-y-2">
                <GoLink to="/roadmap">The roadmap</GoLink>
                <GoLink to="/features">What is built</GoLink>
                <GoLink to="/devlog">The devlog</GoLink>
              </p>
            </div>
            <ol className="border-t-2 border-ink">
              {releases.map((r) => (
                <li key={r.v} className="py-3 border-b border-rule grid grid-cols-[4.5rem_1fr] gap-3">
                  <span className="font-mono text-sm text-stamp pt-0.5">{r.v}</span>
                  <span>
                    <span className="font-semibold">{r.name}.</span> <span className="muted">{r.text}</span>
                  </span>
                </li>
              ))}
            </ol>
          </div>
          <div className="mt-6">
            <Stamp tone="ink">Alpha</Stamp>
          </div>
        </div>
      </Section>

      {/* How you can help */}
      <Section id="help" kicker="How you can help" title="Pick what you enjoy">
        <ul className="grid gap-6 md:grid-cols-3">
          <li className="sheet p-6 flex flex-col">
            <h3 className="heading">Test what we build</h3>
            <p className="mt-2 text-[0.9375rem] muted flex-1">
              Play a session and tell us in <span className="font-mono text-ink">#playtest-feedback</span> on Discord what you did, what you
              expected, and what broke. That note often becomes the next fix.
            </p>
            <p className="mt-5 flex flex-wrap gap-x-6 gap-y-2">
              <GoLink to={DISCORD_URL}>#playtest-feedback on Discord</GoLink>
              <GoLink to="/playtest">Join the playtest</GoLink>
            </p>
          </li>
          <li className="sheet p-6 flex flex-col">
            <h3 className="heading">Pick an issue</h3>
            <p className="mt-2 text-[0.9375rem] muted flex-1">
              Every piece of work is a GitHub issue that names its files and how to prove it. Say you are on it, open a pull request,
              and a maintainer reviews it with you.
            </p>
            <p className="mt-5 flex flex-wrap gap-x-6 gap-y-2">
              <GoLink to={issuesUrl("is:open is:issue no:assignee")}>Open issues</GoLink>
              <GoLink to={issuesUrl('is:open is:issue label:"good first issue"')}>
                {goodFirst > 0 ? `Good first issues (${goodFirst})` : "Good first issues"}
              </GoLink>
            </p>
          </li>
          <li className="sheet p-6 flex flex-col">
            <h3 className="heading">Bring a skill</h3>
            <p className="mt-2 text-[0.9375rem] muted">Most of this list is not code. We need people for:</p>
            <ul className="mt-4 flex flex-wrap gap-2 flex-1 content-start" aria-label="Skills we need">
              {skills.map((s) => (
                <li key={s} className="font-mono text-[0.75rem] uppercase tracking-[0.06em] border border-ink px-2 py-1">
                  {s}
                </li>
              ))}
            </ul>
            <p className="mt-5">
              <GoLink to="/contribute">Start contributing</GoLink>
            </p>
          </li>
        </ul>
        <div className="mt-10 border-l-4 border-sign pl-5 md:pl-6 max-w-3xl">
          <h3 className="kicker mb-1">Becoming a maintainer</h3>
          <p>
            Maintainers come from contributors: show steady commitment to the roadmap and land high-quality code through reviewed pull
            requests.
          </p>
        </div>
      </Section>

      {/* Closing */}
      <div className="band border-y-2 border-ink">
        <div className="wrap py-14 md:py-20 grid gap-8 lg:grid-cols-[1.4fr_1fr] lg:items-end">
          <div>
            <p className="kicker mb-4">Come build it with us</p>
            <p className="font-display font-bold uppercase leading-[1] text-[clamp(1.9rem,4.2vw,3rem)] [text-wrap:balance]">
              An ambitious community project, and we'd like you in it.
            </p>
            <p className="lede mt-5">
              We are looking forward to connecting, learning, and building together, and to making some lifelong friends along the
              way.
            </p>
          </div>
          <div className="flex flex-wrap gap-3 lg:justify-end">
            <a href={DISCORD_URL} className="btn btn-primary">
              <DiscordIcon className="w-4 h-4" /> Join the Discord
            </a>
            <Link to="/contribute" className="btn btn-ghost">
              Start contributing <Arrow />
            </Link>
          </div>
        </div>
      </div>

      <p className="wrap pt-10 text-sm muted">
        Life Framework continues the{" "}
        <a href="https://github.com/EveronLife/EveronLife" className="link">
          Everon Life
        </a>{" "}
        framework by Arkensor (MIT). Its <code>EL_</code> class prefix is now <code>LF_</code>. See the{" "}
        <a href={blob("README.md")} className="link">
          README
        </a>{" "}
        for credits.
      </p>
    </>
  );
};

export default Home;
