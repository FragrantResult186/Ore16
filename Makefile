CUBIOMES     ?= libs/cubiomes-bedrock
CHUNKSAMPLER ?= libs/ChunkSampler

CXX      := g++

# cmd.exe keeps the quotes, sh drops them
ifeq ($(shell echo "cmd"),"cmd")
    MKDIR = if not exist $(subst /,\,$(1)) mkdir $(subst /,\,$(1))
    CLEAN = if exist build rmdir /s /q build & del /q place.exe verify.exe 2>nul
else
    MKDIR = mkdir -p $(1)
    CLEAN = rm -rf build place verify place.exe verify.exe
endif

STD      := -std=c++20
CXXFLAGS  = -O3 -march=native $(STD) -Wall -Wno-parentheses -Wno-reorder -MMD -MP \
            -Isrc/common -I$(CHUNKSAMPLER) -I$(CUBIOMES)

COMMON  := Feature Vein
PLACE   := Place CornerWindow ChunkSolver
VERIFY  := Verify Checker Terrain Cluster BiomeMap
TERRAIN := abstract_random noise terrain noise_column_sampler chunk_noise_sampler aquifer_sampler md5

COMMON_OBJS  := $(COMMON:%=build/common/%.o)
PLACE_OBJS   := $(PLACE:%=build/place/%.o) $(COMMON_OBJS)
VERIFY_OBJS  := $(VERIFY:%=build/verify/%.o) build/common/Caves.o $(COMMON_OBJS) $(TERRAIN:%=build/chunksampler/%.o) \
                $(CUBIOMES)/libcubiomes.a

all: place verify

place: $(PLACE_OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $^ -lpthread

verify: $(VERIFY_OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $^ -lpthread

$(CUBIOMES)/libcubiomes.a:
	$(MAKE) -C $(CUBIOMES) release

build/%.o: src/%.cpp
	@$(call MKDIR,$(dir $@))
	$(CXX) $(CXXFLAGS) -c $< -o $@

build/chunksampler/%.o: $(CHUNKSAMPLER)/%.cpp
	@$(call MKDIR,$(dir $@))
	$(CXX) $(CXXFLAGS) -c $< -o $@

build/verify/BiomeMap.o: STD := -std=c++17

clean:
	$(CLEAN)

-include $(wildcard build/*/*.d)
