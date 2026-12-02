import { ClipPlayer, Figure, GoLink, PageHeader, RouteMap, Section, SourceNote, Stamp } from "@/components/ui";
import { DevTrack, LayerTag, MilestoneList } from "@/components/MilestoneList";
import { RoadmapTree } from "@/components/RoadmapTree";
import { CORE_VS_PACK_URL, CURRENT_MILESTONE, devTrack, githubData, siteData, still } from "@/lib/content";

const Roadmap = () => {
  return (
    <>
      <PageHeader kicker="Roadmap" title="The Tree of Life">
        <p>
          The island ships in releases, and the milestones on GitHub track the work behind them. Work that is merged but not yet
          played by a person is marked "Built, not verified", never "Done". Below the milestones, the Tree of Life sorts the same
          issues by topic. Find an open branch and claim it.
        </p>
      </PageHeader>

      <div className="wrap mb-8">
        <div className="sheet p-5 md:p-8 grid gap-8 lg:grid-cols-[1fr_1fr]">
          <div>
            <p className="kicker mb-2">Now</p>
            <h2 className="display-3">The whole island, playable and polished</h2>
            <p className="mt-3 muted">
              The focus is getting every place and interaction on Everon to work and look right, including placements, screens,
              the server and the community around it. New systems wait until that is solid.
            </p>
            <p className="mt-4 flex flex-wrap gap-x-6 gap-y-2">
              <GoLink to="/features">What is built</GoLink>
              <GoLink to="/news">Release notes</GoLink>
            </p>
          </div>
          <div>
            <p className="kicker mb-2">Built so far</p>
            <ul className="border-t-2 border-ink">
              {[
                ["0.5.0", "Prison, turf, the reserve depot, aging goods, a tow truck"],
                ["0.4.0", "Crew jobs, hideouts, the prison break, flying, the south outpost"],
                ["0.3.0", "Mining, logging, trucks, the booking desk, gangs, homes"],
              ].map(([v, t]) => (
                <li key={v} className="grid grid-cols-[4rem_1fr] gap-3 py-2.5 border-b border-rule">
                  <span className="font-mono text-sm text-stamp">{v}</span>
                  <span>{t}</span>
                </li>
              ))}
            </ul>
          </div>
        </div>
      </div>

      <div className="wrap mb-8">
        <div className="sheet p-5 md:p-8">
          <p className="kicker mb-4">Where we are on the road</p>
          <RouteMap current={CURRENT_MILESTONE} compact />
        </div>
      </div>

      <Section id="milestones" kicker="By milestone" title="The milestones">
        <div className="grid gap-8">
          <div className="grid gap-x-10 gap-y-4 muted md:grid-cols-2 lg:grid-cols-3 lg:items-start">
            <p>
              Every branch is tagged <LayerTag layer="Core" /> or <LayerTag layer="Flagship" />. The core decides what the game can do.
              It holds the systems any server can run. The flagship pack decides what our server is. It holds the places, names,
              prices, period look, vehicle catalogue, and story of 1989 Everon.
            </p>
            <p>
              They are two addons: the <code>LifeFramework</code> core and the <code>LF_Everon1989</code> pack. Another community can
              swap our pack for their own and keep the core.
            </p>
            <p>
              Each epic is a branch, with its sub-issues listed in build order. ✓ is done, ◐ has someone on it, ○ is open. An item shows a tag
              only when its side differs from its branch. Click one to read it on GitHub.
            </p>
            <p>
              <GoLink to={CORE_VS_PACK_URL}>Core vs pack</GoLink>
            </p>
          </div>
          <MilestoneList />
          {devTrack() && (
            <div>
              <p className="kicker mb-3">Beside the milestones</p>
              <DevTrack />
            </div>
          )}
        </div>
        <div className="mt-6">
          <SourceNote source={githubData.source} fetchedAt={githubData.fetchedAt} />
        </div>
      </Section>

      <RoadmapTree />

      <Section id="loop" kicker="The bar for M1" title="One loop, start to finish">
        <div className="grid gap-10 lg:grid-cols-[1fr_1.4fr]">
          <p className="lede muted">
            A stranger joins a dedicated server and gets through this without asking anyone. Every step gives feedback in the world and
            is checked from the player's view. Then we restart the server, and what they earned is still there.
          </p>
          <ol className="border-t-2 border-ink">
            {siteData.loop.map((step, i) => (
              <li key={step} className="grid grid-cols-[2.5rem_1fr] gap-3 py-3 border-b border-rule">
                <span className="font-mono text-sm text-ink-2 pt-0.5">{String(i + 1).padStart(2, "0")}</span>
                <span>{step}</span>
              </li>
            ))}
          </ol>
        </div>
      </Section>

      <Section id="village" kicker="Captured in the game" title="From the playtest village" aside={<Stamp tone="ink">Work in progress</Stamp>}>
        <p className="lede mb-10 muted">
          Our test world used to be a white grid with the sites in a row. Now it is a small 1989 village built from vanilla
          Everon buildings, with every M1 site on one street and the test fixtures fenced off to the side. Every picture here is a
          capture from the game, linked to the pull request it came from.
        </p>
        <div className="grid gap-8 lg:grid-cols-[1.6fr_1fr] lg:items-start">
          <Figure still={still("village-square")} sizes="(min-width: 1024px) 700px, 100vw" />
          <div className="grid gap-8 md:grid-cols-2 lg:grid-cols-1">
            <Figure still={still("village-post")} sizes="(min-width: 1024px) 400px, (min-width: 768px) 50vw, 100vw" />
            <Figure still={still("village-police")} sizes="(min-width: 1024px) 400px, (min-width: 768px) 50vw, 100vw" />
          </div>
        </div>
        <div className="grid gap-8 md:grid-cols-2 mt-8">
          <Figure still={still("village-fuel")} />
          <Figure still={still("sign-board")} />
        </div>
        <h3 className="kicker mt-16 mb-4">Before the village</h3>
        <div className="grid gap-8 lg:grid-cols-2 lg:items-start">
          <ClipPlayer clip={siteData.media.clips[0]} />
          <Figure still={still("street-row")} />
        </div>
      </Section>

      <Section id="plans" kicker="Planning" title="Detailed plans">
        <p className="kicker mb-3">The scoped plan</p>
        <ul className="flex flex-wrap gap-x-6 gap-y-3">
          {[
            ["Roadmap index", "/docs/roadmap"],
            ["M1 plan", "/docs/roadmap-m1-playtest-town"],
            ["M2 outline", "/docs/roadmap-m2-outline"],
            ["M3 outline", "/docs/roadmap-m3-outline"],
            ["M2.5 outline", "/docs/roadmap-m2-5-outline"],
            ["M4 outline", "/docs/roadmap-m4-outline"],
            ["M5 outline", "/docs/roadmap-m5-outline"],
            ["Scope cards", "/docs/roadmap-scopes"],
            ["Testing plan", "/docs/roadmap-testing"],
          ].map(([label, to]) => (
            <li key={to}>
              <GoLink to={to}>{label}</GoLink>
            </li>
          ))}
        </ul>
      </Section>
    </>
  );
};

export default Roadmap;
