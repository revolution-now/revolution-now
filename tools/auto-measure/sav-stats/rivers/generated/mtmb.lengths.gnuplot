#!/usr/bin/env -S gnuplot -p
set datafile separator comma

$CSVData << EOF
"length","count"
"1","0.000000"
"2","0.000000"
"3","0.000000"
"4","12.730400"
"5","4.757000"
"6","1.841000"
"7","1.466500"
"8","1.010700"
"9","0.603000"
"10","0.370800"
"11","0.257200"
"12","0.172400"
"13","0.116800"
"14","0.076000"
"15","0.049700"
"16","0.037600"
"17","0.025300"
"18","0.017200"
"19","0.014700"
"20","0.009800"
"21","0.005900"
"22","0.005900"
"23","0.003000"
"24","0.002900"
"25","0.002100"
"26","0.001700"
"27","0.001500"
"28","0.001000"
"29","0.000500"
"30","0.000400"
"31","0.000800"
"32","0.000400"
"33","0.000200"
"34","0.000100"
"35","0.000100"
"36","0.000200"
"37","0.000100"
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
