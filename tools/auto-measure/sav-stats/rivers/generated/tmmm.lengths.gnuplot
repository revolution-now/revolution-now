#!/usr/bin/env -S gnuplot -p
set datafile separator comma

$CSVData << EOF
"length","count"
"1","0.000000"
"2","0.000000"
"3","0.000000"
"4","7.927100"
"5","3.447300"
"6","1.532800"
"7","1.219000"
"8","0.876700"
"9","0.566800"
"10","0.387800"
"11","0.274700"
"12","0.192100"
"13","0.140200"
"14","0.106200"
"15","0.067900"
"16","0.049400"
"17","0.036300"
"18","0.023100"
"19","0.019600"
"20","0.012500"
"21","0.011300"
"22","0.008500"
"23","0.004900"
"24","0.004200"
"25","0.002600"
"26","0.002500"
"27","0.002000"
"28","0.000900"
"29","0.001200"
"30","0.000400"
"31","0.000500"
"32","0.000500"
"33","0.000500"
"34","0.000100"
"35","0.000100"
"36","0.000100"
"37","0.000300"
"38","0.000100"
"39","0.000000"
"40","0.000100"
"41","0.000000"
"42","0.000200"
EOF

outfile = system( "mktemp /tmp/gnuplot-XXXXXX.png" )

set term png size 1920,1200 font "Fira Sans,14"
set output outfile

set title "River Length Histogram (generated) (tmmm) [10000]"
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
