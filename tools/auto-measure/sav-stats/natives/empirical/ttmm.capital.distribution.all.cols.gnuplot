#!/usr/bin/env -S gnuplot -p
set datafile separator comma

$CSVData << EOF
"x","total"
"1","0.0"
"2","0.0"
"3","0.0"
"4","0.0"
"5","0.0"
"6","0.0"
"7","0.0"
"8","0.027625"
"9","0.028875"
"10","0.0305"
"11","0.0286875"
"12","0.02475"
"13","0.0255"
"14","0.0224375"
"15","0.0205"
"16","0.0204375"
"17","0.0218125"
"18","0.0215625"
"19","0.0215"
"20","0.0223125"
"21","0.0215625"
"22","0.0208125"
"23","0.0218125"
"24","0.022875"
"25","0.0225"
"26","0.0220625"
"27","0.0235625"
"28","0.0221875"
"29","0.0249375"
"30","0.0224375"
"31","0.0249375"
"32","0.0204375"
"33","0.024375"
"34","0.0238125"
"35","0.0233125"
"36","0.0195625"
"37","0.0191875"
"38","0.021125"
"39","0.0231875"
"40","0.0216875"
"41","0.0205"
"42","0.022625"
"43","0.0224375"
"44","0.023"
"45","0.0243125"
"46","0.028875"
"47","0.0264375"
"48","0.026125"
"49","0.0243125"
"50","0.0185"
"51","0.0"
"52","0.0"
"53","0.0"
"54","0.0"
"55","0.0"
"56","0.0"
EOF

outfile = system( "mktemp /tmp/gnuplot-XXXXXX.png" )

set term png size 1920,1200 font "Fira Sans,14"
set output outfile

set title "Capital Settlement Distribution by Column (empirical) (ttmm) [2000]"
set key outside right
set grid
set xlabel "X"
set ylabel "Fraction per Column"
set key autotitle columnhead
set xrange [1:56]
set yrange [0:.1]
plot for [col=2:*] $CSVData using 1:col with lines lw 3

set output
system sprintf( "eog --fullscreen '%s' >/dev/null 2>&1 &", outfile )
