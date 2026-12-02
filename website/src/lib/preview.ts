// The 0.4.0 "coming next" page (/next) has three states.
//
//   off      (default)  Not built. /next answers 404. This is what a normal build and the Pages deploy from main produce.
//   preview             `VITE_PREVIEW_040=1 npm run build`. /next is built and readable by address, with a
//                       noindex tag, a "Preview" stamp, no sitemap row and no link from any page.
//   live                RELEASE_040_LIVE = true. /next is indexed, in the sitemap, with no preview stamp.
//
// To publish at the 0.4.0 release: flip RELEASE_040_LIVE, check the page text against the final release
// notes, and add links to /next from the Features and News pages in the same pull request.
export const RELEASE_040_LIVE = false;

export const SHOW_040 = RELEASE_040_LIVE || import.meta.env.VITE_PREVIEW_040 === "1";
