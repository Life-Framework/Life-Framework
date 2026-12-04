import { GoLink, PageHeader, Section } from "@/components/ui";
import { useData } from "@/lib/data";

type Picture = { id: string; src: string; srcSet: string; width: number; height: number; caption: string };
type Shot = Omit<Picture, "id" | "caption">;
type Pair = { id: string; caption: string; before: Shot; after: Shot };
type GalleryData = { pictures: Picture[]; count: number; pairs: Pair[] };

const SIZES = "(min-width: 1024px) 380px, (min-width: 640px) 50vw, 100vw";
const PAIR_SIZES = "(min-width: 1024px) 380px, (min-width: 640px) 45vw, 100vw";

const Half = ({ shot, label, alt }: { shot: Shot; label: "Before" | "After"; alt: string }) => (
  <div className="relative">
    <img
      src={shot.src}
      srcSet={shot.srcSet}
      sizes={PAIR_SIZES}
      width={shot.width}
      height={shot.height}
      alt={`${label}: ${alt}`}
      loading="lazy"
      decoding="async"
      className="aspect-video w-full object-cover"
    />
    <span className="absolute left-2 top-2 bg-ink px-1.5 py-0.5 text-[0.7rem] font-semibold uppercase tracking-wider text-paper">
      {label}
    </span>
  </div>
);

const Gallery = () => {
  const data = useData<GalleryData>("gallery");
  return (
    <>
      <PageHeader kicker="Gallery" title="Captured in the game">
        <p>A few pictures from the playtest village and the island, taken in the game with nothing added.</p>
        {data && data.pairs.length > 0 && (
          <p className="text-[1rem] muted">
            <a href="#before-after" className="link">Before and after</a> shows the village and item polish on the dev branch.
          </p>
        )}
      </PageHeader>
      <div className="wrap pb-16">
        {!data ? (
          <p className="muted">Loading the gallery.</p>
        ) : (
          <div className="grid gap-x-6 gap-y-10 sm:grid-cols-2 lg:grid-cols-3">
            {data.pictures.map((p, i) => (
              <figure key={p.id} className="photo">
                <img
                  src={p.src}
                  srcSet={p.srcSet}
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
            ))}
          </div>
        )}
      </div>
      {data && data.pairs.length > 0 && (
        <Section id="before-after" kicker="On the dev branch" title="Before and after">
          <p className="lede muted mb-8 max-w-3xl">
            Village buildings, night lighting, a few fixes and new item models, each shown as it was and as it is now. These are on the dev
            branch and come in the next build. The server does not have them yet.
          </p>
          <div className="grid gap-x-6 gap-y-10 md:grid-cols-2">
            {data.pairs.map((p) => (
              <figure key={p.id} className="photo">
                <div className="grid gap-1 sm:grid-cols-2">
                  <Half shot={p.before} label="Before" alt={p.caption} />
                  <Half shot={p.after} label="After" alt={p.caption} />
                </div>
                <figcaption>{p.caption}</figcaption>
              </figure>
            ))}
          </div>
        </Section>
      )}
      <div className="wrap pb-16 flex flex-wrap gap-x-8 gap-y-3">
        <GoLink to="/features">What each system does</GoLink>
        <GoLink to="/roadmap">Roadmap</GoLink>
      </div>
    </>
  );
};

export default Gallery;
