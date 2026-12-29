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
"8","0.0425625"
"9","0.043125"
"10","0.034625"
"11","0.029125"
"12","0.02775"
"13","0.0208125"
"14","0.019125"
"15","0.017"
"16","0.01725"
"17","0.0174375"
"18","0.0161875"
"19","0.0191875"
"20","0.018125"
"21","0.0208125"
"22","0.0195"
"23","0.0215625"
"24","0.0221875"
"25","0.02275"
"26","0.0243125"
"27","0.024875"
"28","0.0245625"
"29","0.0248125"
"30","0.024"
"31","0.021625"
"32","0.02025"
"33","0.0199375"
"34","0.0194375"
"35","0.015375"
"36","0.015375"
"37","0.0169375"
"38","0.0168125"
"39","0.0153125"
"40","0.0176875"
"41","0.020125"
"42","0.02225"
"43","0.021625"
"44","0.0241875"
"45","0.029375"
"46","0.0281875"
"47","0.0323125"
"48","0.029625"
"49","0.032625"
"50","0.02925"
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

set title "Capital Settlement Distribution by Column (empirical) (bbmm) [2000]"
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
