audio: audio.cpp FFT.cpp FFT.hpp
	g++ -std=c++20 -O3 audio.cpp FFT.cpp -o audio -lpulse-simple -lpulse -lraylib -lm

clean:
	rm -f audio

.PHONY: clean
