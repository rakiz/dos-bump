CC       = cc
BUILDDIR = build
CFLAGS   = -O2 -std=c99 -Wall -I$(BUILDDIR) $(shell sdl2-config --cflags)
LDFLAGS  = $(shell sdl2-config --libs) -lm

all: $(BUILDDIR)/bump $(BUILDDIR)/bump_hires

$(BUILDDIR)/bump: bump.c video.h $(BUILDDIR)/map4_raw.h | $(BUILDDIR)
	$(CC) $(CFLAGS) -o $@ bump.c $(LDFLAGS)

$(BUILDDIR)/bump_hires: bump_hires.c video.h stb_image.h | $(BUILDDIR)
	$(CC) $(CFLAGS) -o $@ bump_hires.c $(LDFLAGS)

$(BUILDDIR)/map4_raw.h: ../MAP4.RAW | $(BUILDDIR)
	xxd -i -n MAP4_RAW $< | sed 's/^unsigned/static const unsigned/' > $@

# generer des heightmaps PNG pour bump_hires
maps: | $(BUILDDIR)
	python3 ../UTILS/mkmap.py generate water    "DefCoN"      $(BUILDDIR)/water_defcon.png
	python3 ../UTILS/mkmap.py generate water    ".rAkIz."     $(BUILDDIR)/water_rakiz.png
	python3 ../UTILS/mkmap.py generate ripples  "ArraKiS"     $(BUILDDIR)/ripples_arrakis.png
	python3 ../UTILS/mkmap.py generate plasma   "Ultima Fanz" $(BUILDDIR)/plasma_ultima_fanz.png
	python3 ../UTILS/mkmap.py generate marble   "ArraKiS"     $(BUILDDIR)/marble_arrakis.png
	python3 ../UTILS/mkmap.py generate pyramids "DefCoN"      $(BUILDDIR)/pyramids_defcon.png
	python3 ../UTILS/mkmap.py generate water                  $(BUILDDIR)/water.png
	python3 ../UTILS/mkmap.py generate plasma                 $(BUILDDIR)/plasma.png
	python3 ../UTILS/mkmap.py generate marble                 $(BUILDDIR)/marble.png
	python3 ../UTILS/mkmap.py generate ripples                $(BUILDDIR)/ripples.png
	python3 ../UTILS/mkmap.py generate pyramids               $(BUILDDIR)/pyramids.png

$(BUILDDIR):
	mkdir -p $(BUILDDIR)

clean:
	rm -rf $(BUILDDIR)

.PHONY: all clean maps
