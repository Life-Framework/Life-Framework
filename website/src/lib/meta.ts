// Title, description, and share image for every route. The prerender writes these into each
// page's <head>; the client updates the title on navigation.
import { docs } from "@/lib/content";
import { RELEASE_040_LIVE, SHOW_040 } from "@/lib/preview";

// Where the site is served.
export const SITE_URL = "https://life-framework.org";
export const SITE_NAME = "Life Framework";

export type PageMeta = { title: string; description: string; og: string; path: string; noindex?: boolean };

const pages: Record<string, Omit<PageMeta, "path">> = {
  "/": {
    title: "Life Framework: life and roleplay on 1989 Everon for Arma Reforger",
    description:
      "An open-source life and roleplay game for Arma Reforger on 1989 Everon: crews, police, prison, turf and a living island. Read the player manual, join the Discord, or pick an issue.",
    og: "home",
  },
  "/roadmap": {
    title: "Roadmap",
    description: "What is built, what we are working on now, and the milestones behind it with their issues and epics, read from GitHub when the site is built.",
    og: "roadmap",
  },
  "/features": {
    title: "Features",
    description: "What is built for Everon 1989, release by release: prison and turf, crews and hideouts, jobs and trucks, police, medics and more, with pictures from the game.",
    og: "roadmap",
  },
  "/gallery": {
    title: "Gallery",
    description: "Pictures taken in the game on Everon: prison, turf, the reserve depot, hideouts, jobs and the villages.",
    og: "roadmap",
  },
  "/playtest": {
    title: "Join the playtest",
    description: "How to play Life Framework: the Workshop mod, the alpha server sessions on Discord, the playtest download and where to send feedback.",
    og: "home",
  },
  "/news": {
    title: "News",
    description: "What is new in each release, in plain words: 0.5.0 prison and turf, 0.4.0 crews and flying, 0.3.0 jobs and trucks, and the earlier playtest builds.",
    og: "devlog",
  },
  "/join": {
    title: "Join Life Framework",
    description:
      "An open-source life and roleplay framework for Arma Reforger, early test build. Join the Discord, then try the playtest.",
    og: "home",
  },
  "/devlog": {
    title: "Devlog",
    description: "Every merged pull request and recorded decision, newest first, with one line on each.",
    og: "devlog",
  },
  "/servers": {
    title: "For server owners",
    description: "What the framework gives a server owner, what the 1989 Everon flagship adds, how it is configured, and the licences.",
    og: "servers",
  },
  "/alpha": {
    title: "Join the alpha",
    description: "How to ask for an invite to Life Framework | Everon 1989 (Alpha): the password gate, announced sessions, 24 hour wipe notice, and when it opens to everyone.",
    og: "servers",
  },
  "/contribute": {
    title: "Contribute",
    description: "How to pick up a scope: read AGENTS.md, take an issue, prove it in the world, open a pull request. Agents and people welcome.",
    og: "contribute",
  },
  "/decisions": {
    title: "Decisions",
    description: "The design calls that set the taste of Life Framework, each one dated, with why and what it means for code.",
    og: "decisions",
  },
  "/support": {
    title: "Support the project",
    description: "What running Life Framework costs, where donations go, and how to give. A donation buys nothing in the game.",
    og: "home",
  },
  "/config": {
    title: "Config generator",
    description: "Build a Life Framework owner config.json in the browser: a form from the config schema, live validation, and a file with only the values you changed.",
    og: "docs",
  },
  "/config/reference": {
    title: "Config reference",
    description: "Every field of the Life Framework owner config.json: type, default, range and meaning, record-key formats, examples, and how to check a file before a restart.",
    og: "docs",
  },
  "/credits": {
    title: "Credits",
    description: "The projects Life Framework builds on, the music and voice licences, the tools, and the people who have shipped code.",
    og: "home",
  },
  "/rules": {
    title: "Server rules",
    description: "The town rules of the Life Framework Everon 1989 flagship server, the same text as the town board and the Discord pin.",
    og: "home",
  },
  "/docs": {
    title: "Docs",
    description: "Direction, decisions, the roadmap scopes, and the community guides, rendered from the repository.",
    og: "docs",
  },
  // Hidden until the 0.4.0 release (src/lib/preview.ts): absent unless a preview build or the live flag asks for it.
  ...(SHOW_040
    ? {
        "/next": {
          title: "Coming in 0.4.0",
          description:
            "A look at the 0.4.0 alpha build in pictures: crew jobs and hideouts, the prison break, a pilot license and a civilian helicopter, the carry ladder, and the south outpost.",
          og: "roadmap",
          noindex: !RELEASE_040_LIVE,
        },
      }
    : {}),
};

export function metaFor(pathname: string): PageMeta {
  let path = pathname.replace(/\/+$/, "") || "/";
  // /join/<source> is the /join page, tagged for one community (content/outreach-sources.json).
  if (/^\/join\/[^/]+$/.test(path)) path = "/join";
  const page = pages[path];
  if (page) return { ...page, path };
  const m = /^\/docs\/([^/]+)$/.exec(path);
  const doc = m && docs.find((d) => d.slug === m[1]);
  if (doc) return { title: doc.title, description: doc.description || pages["/docs"].description, og: "docs", path };
  return { title: "Page not found", description: "There is nothing at this address.", og: "home", path, noindex: true };
}

export const fullTitle = (m: PageMeta) => (m.path === "/" ? m.title : `${m.title} | ${SITE_NAME}`);

// Routes the prerender writes, besides the 404 page.
export function allRoutes(): string[] {
  return [...Object.keys(pages), ...docs.filter((d) => d.href.startsWith("/docs/")).map((d) => d.href)];
}

// The routes that go in sitemap.xml: every route except an unlisted preview page.
export const sitemapRoutes = (): string[] => allRoutes().filter((r) => r !== "/next" || RELEASE_040_LIVE);
