#!/usr/bin/env -S gnuplot -p
set datafile separator comma

$CSVData << EOF
"length","count"
"1","0.000000"
"2","0.000000"
"3","0.000000"
"4","5.858200"
"5","3.155700"
"6","1.700700"
"7","1.199200"
"8","0.872700"
"9","0.599900"
"10","0.419900"
"11","0.304700"
"12","0.223300"
"13","0.158600"
"14","0.117300"
"15","0.089300"
"16","0.061100"
"17","0.049500"
"18","0.031000"
"19","0.027700"
"20","0.019900"
"21","0.014800"
"22","0.011400"
"23","0.008700"
"24","0.008400"
"25","0.005100"
"26","0.004300"
"27","0.003600"
"28","0.001600"
"29","0.001200"
"30","0.001500"
"31","0.000300"
"32","0.000900"
"33","0.000900"
"34","0.000200"
"35","0.000600"
"36","0.000400"
"37","0.000200"
"38","0.000200"
"39","0.000400"
"40","0.000000"
"41","0.000100"
"42","0.000100"
"43","0.000100"
"44","0.000100"
"45","0.000000"
"46","0.000000"
"47","0.000200"
"48","0.000000"
"49","0.000000"
"50","0.000200"
"51","0.000000"
"52","0.000100"
EOF

outfile = system( "mktemp /tmp/gnuplot-XXXXXX.png" )

set term png size 1920,1200 font "Fira Sans,14"
set output outfile

set title "River Length Histogram (generated) (mbmt) [10000]"
set key outside right
set grid
set xlabel "Length"
set ylabel "Count Per Map"
set key autotitle columnhead
set xrange [1:20]
set yrange [0:20]
plot for [col=2:*] $CSVData using 1:col with lines lw 3

set output
system sprintf( "eog --fullscreen '%s' >/dev/null 2>&1 &", outfile )
