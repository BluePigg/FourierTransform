terminal: terminal.cpp FFT.cpp FFT.hpp
	g++ -std=c++20 -O3 terminal.cpp FFT.cpp -o terminal -lpulse-simple -lpulse -lm

clean:
	rm -f audio

.PHONY: clean
