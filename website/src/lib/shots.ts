// Pictures from content/gallery.json (`featured` or `usedByPages`), converted to webp by scripts/gallery.mjs.
// A source 1280 px wide or more gets a 640 and a 1280 file; a smaller one only the 640. Pass `small` for a
// picture whose source is narrower than 1280, or the 1280 address would not exist.
export type Shot = { file: string; alt: string; small?: boolean };

export function shotAttrs(s: Shot): { src: string; srcSet?: string } {
  const base = `/gallery/${s.file}`;
  if (s.small) return { src: `${base}-640.webp` };
  return { src: `${base}-1280.webp`, srcSet: `${base}-640.webp 640w, ${base}-1280.webp 1280w` };
}
