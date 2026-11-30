#!/usr/bin/env -S gnuplot -p
set datafile separator comma

$CSVData << EOF
"length","count"
"1","0.000000"
"2","0.000000"
"3","0.000000"
"4","12.302200"
"5","4.610100"
"6","1.776400"
"7","1.367700"
"8","0.923800"
"9","0.529800"
"10","0.341300"
"11","0.224600"
"12","0.149900"
"13","0.104000"
"14","0.064500"
"15","0.043900"
"16","0.030800"
"17","0.019000"
"18","0.016400"
"19","0.012800"
"20","0.006400"
"21","0.005800"
"22","0.003100"
"23","0.002600"
"24","0.001800"
"25","0.001400"
"26","0.000700"
"27","0.000900"
"28","0.000300"
"29","0.000700"
"30","0.000200"
"31","0.000000"
"32","0.000200"
"33","0.000000"
"34","0.000100"
"35","0.000100"
"36","0.000200"
"37","0.000000"
"38","0.000100"
"39","0.000000"
"40","0.000000"
"41","0.000000"
"42","0.000100"
EOF

outfile = system( "mktemp /tmp/gnuplot-XXXXXX.png" )

set term png size 1920,1200 font "Fira Sans,14"
set output outfile

set title "River Length Histogram (generated) (mtmt) [10000]"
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
