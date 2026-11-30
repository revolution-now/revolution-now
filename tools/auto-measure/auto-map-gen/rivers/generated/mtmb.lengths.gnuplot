#!/usr/bin/env -S gnuplot -p
set datafile separator comma

$CSVData << EOF
"length","count"
"1","0.000000"
"2","0.000000"
"3","0.000000"
"4","12.772000"
"5","4.798000"
"6","1.849700"
"7","1.452000"
"8","0.999500"
"9","0.603500"
"10","0.380000"
"11","0.263300"
"12","0.172100"
"13","0.111900"
"14","0.079500"
"15","0.053600"
"16","0.036900"
"17","0.028800"
"18","0.019400"
"19","0.014800"
"20","0.011100"
"21","0.006400"
"22","0.004600"
"23","0.004700"
"24","0.002900"
"25","0.001600"
"26","0.001200"
"27","0.001100"
"28","0.000800"
"29","0.000600"
"30","0.000300"
"31","0.000200"
"32","0.000100"
"33","0.000100"
"34","0.000200"
"35","0.000100"
"36","0.000100"
"37","0.000100"
"38","0.000100"
"39","0.000100"
"40","0.000000"
"41","0.000000"
"42","0.000100"
EOF

outfile = system( "mktemp /tmp/gnuplot-XXXXXX.png" )

set term png size 1920,1200 font "Fira Sans,14"
set output outfile

set title "River Length Histogram (generated) (mtmb) [10000]"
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
