// Checks that every route answers with its own prerendered page.
//
//   node scripts/check-routes.mjs --dist                         # the local build, served like Pages
//   node scripts/check-routes.mjs https://life-framework.org
//
// Each route must answer 200 with its own <title>, a description, a canonical link, and an
// og:image that exists; old addresses must redirect; an unknown path must answer 404 with
// the not-found page. Markers prove the page body was rendered, not an empty shell.

import { readFileSync } from "node:fs";
import { startServer } from "./serve-dist.mjs";

const useDist = process.argv.includes("--dist");
let server = null;
let base = (process.argv.slice(2).find((a) => !a.startsWith("--")) || "https://life-framework.org").replace(/\/$/, "");
if (useDist) {
  server = await startServer(4199);
  base = "http://127.0.0.1:4199";
}

// route -> text that only that page renders
const pages = {
  "/": "We are building the modern Life Framework",
  "/roadmap": "The Tree of Life",
  "/playtest": "Download the playtest and play",
  "/news": "What is new in each playtest build",
  "/join": "An open-source life and roleplay framework for Arma Reforger",
  "/devlog": "What changed, day by day",
  "/servers": "Host it, tune it, build on it",
  "/alpha": "Join the Everon 1989 alpha",
  "/contribute": "Join the Discord",
  "/decisions": "The calls that set the taste",
  "/support": "Where the money goes",
  "/config": "Build your server config",
  "/config/reference": "Every field of your config",
  "/credits": "Projects we build on and borrow from",
  "/rules": "These rules hold for everyone in town",
  "/docs": "The paperwork",
  "/docs/direction": "What we are building",
  "/docs/playtest": "Open the playtest",
  "/docs/contributing": "Contributing to Life Framework",
  "/docs/roadmap": "The gameplay and release plan",
  "/docs/roadmap-m1-playtest-town": "The player journey",
  "/docs/setup": "Set up your tools",
};
const redirects = {
  "/philosophy": "/",
  "/team": "/contribute",
  "/documentation": "/docs",
  "/docs/decisions": "/decisions",
  "/docs/credits": "/credits",
};

let failed = 0;
const fail = (msg) => {
  failed++;
  console.log(`FAIL ${msg}`);
};
const ok = (msg) => console.log(`ok   ${msg}`);

const titles = new Set();
for (const [route, marker] of Object.entries(pages)) {
  const res = await fetch(base + route, { redirect: "manual" });
  const html = await res.text();
  if (res.status !== 200) {
    fail(`${route} -> ${res.status}`);
    continue;
  }
  const title = /<title>([^<]*)<\/title>/.exec(html)?.[1];
  const problems = [];
  if (!title) problems.push("no <title>");
  else if (titles.has(title)) problems.push(`title "${title}" is not unique`);
  else titles.add(title);
  if (!/<meta name="description" content="[^"]{20,}"/.test(html)) problems.push("no description");
  if (!/<link rel="canonical" href="https?:\/\/[^"]+"/.test(html)) problems.push("no canonical");
  if (!html.includes(marker)) problems.push(`body is missing "${marker}"`);
  const og = /<meta property="og:image" content="https?:\/\/[^/]+(\/[^"]+)"/.exec(html)?.[1];
  if (!og) problems.push("no og:image");
  else {
    const img = await fetch(base + og);
    if (img.status !== 200 || !(img.headers.get("content-type") || "").startsWith("image/")) problems.push(`og:image ${og} -> ${img.status}`);
  }
  if (problems.length) fail(`${route}: ${problems.join("; ")}`);
  else ok(`${route} -> 200 "${title}"`);
}

// The session panel (#1514): a future announced session shows its time; none, or one that has passed, says nothing is
// announced yet and shows no old time. Reads the same website/content/sessions.json the build read.
{
  let next = null;
  try {
    next = JSON.parse(readFileSync(new URL("../content/sessions.json", import.meta.url), "utf8")).next ?? null;
  } catch {
    next = null;
  }
  const when = next ? new Date(next.at) : null;
  // A draft (no `announced`, #1537) is not shown either.
  const future = when !== null && typeof next.announced === "string" && !Number.isNaN(when.getTime()) && when.getTime() > Date.now();
  for (const route of ["/servers", "/alpha"]) {
    const html = await (await fetch(base + route)).text();
    const said = html.includes("No session announced yet");
    const timed = html.includes("<time");
    if (future && (said || !html.includes(`dateTime="${when.toISOString()}"`))) fail(`${route}: a future session is announced but the panel does not show it`);
    else if (!future && (!said || timed)) fail(`${route}: no upcoming session, so the panel must say "No session announced yet" and show no time`);
    else ok(`${route} session panel matches the ${future ? "future" : "past or empty"} fixture`);
  }
}

// The 0.4.0 preview page (src/lib/preview.ts): hidden (404), a noindex preview kept out of the sitemap, or live.
{
  const res = await fetch(`${base}/next`, { redirect: "manual" });
  const html = await res.text();
  const sitemap = await (await fetch(`${base}/sitemap.xml`)).text();
  const inSitemap = /<loc>[^<]*\/next<\/loc>/.test(sitemap);
  if (res.status === 404) {
    if (inSitemap) fail("/next is hidden but is in the sitemap");
    else ok("/next -> 404 (the 0.4.0 page is hidden)");
  } else if (res.status === 200) {
    const noindex = html.includes('<meta name="robots" content="noindex"');
    const stamped = html.includes("Preview. Not released.");
    if (!html.includes("The next alpha build, in pictures")) fail("/next: body is missing its heading");
    else if (noindex && (inSitemap || !stamped)) fail("/next is a preview but is in the sitemap or lacks the Preview stamp");
    else if (!noindex && (!inSitemap || stamped)) fail("/next is live but is not in the sitemap or still shows the Preview stamp");
    else ok(`/next -> 200 (${noindex ? "unlisted preview" : "live"})`);
  } else fail(`/next -> ${res.status}`);
}

for (const [from, to] of Object.entries(redirects)) {
  const res = await fetch(base + from, { redirect: "manual" });
  const loc = res.headers.get("location") || "";
  if (res.status >= 300 && res.status < 400 && (loc === to || loc === base + to)) ok(`${from} -> ${res.status} ${to}`);
  else fail(`${from} -> ${res.status} ${loc} (want a redirect to ${to})`);
}

{
  const res = await fetch(`${base}/no-such-page`, { redirect: "manual" });
  const html = await res.text();
  if (res.status === 404 && html.includes("No such address")) ok("/no-such-page -> 404 with the not-found page");
  else fail(`/no-such-page -> ${res.status}`);
}

for (const asset of ["/sitemap.xml", "/robots.txt", "/favicon.svg", "/favicon.ico", "/docs-images/d732dd0c-d2eb-4432-9753-80884c0ef132-1764498228939.png"]) {
  const res = await fetch(base + asset);
  if (res.status === 200) ok(`${asset} -> 200`);
  else fail(`${asset} -> ${res.status}`);
}

server?.close();
console.log(failed ? `${failed} route check(s) failed` : "all route checks passed");
process.exit(failed ? 1 : 0);
