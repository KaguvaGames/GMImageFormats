#!/bin/bash
# From the laptop: sends the C++ sources to the Mac and tests it there
cd "$(dirname "$0")/../.."; S="source/GMImageFormats_gml/extensions/GMImageFormats/source/src source/GMImageFormats_gml/extensions/GMImageFormats/source/third_party"
tar cf - tests source/GMImageFormats_gml/datafiles $S | ssh macmini 'mkdir -p ~/Github/GMImageFormats && cd ~/Github/GMImageFormats && rm -rf source/GMImageFormats_gml/datafiles '$S' && tar xf -' && ssh macmini "SAN=$SAN bash ~/tools/heavy.sh bash ~/Github/GMImageFormats/tests/run.sh $*"
