#!/usr/bin/env -S gnuplot -p
set datafile separator comma

$CSVData << EOF
"length","count"
"1","0.000000"
"2","0.000000"
"3","0.000000"
"4","12.279400"
"5","4.613700"
"6","1.763100"
"7","1.346600"
"8","0.929800"
"9","0.550800"
"10","0.340800"
"11","0.221500"
"12","0.153400"
"13","0.100300"
"14","0.072200"
"15","0.047700"
"16","0.034100"
"17","0.022000"
"18","0.014700"
"19","0.010600"
"20","0.008800"
"21","0.006500"
"22","0.003500"
"23","0.002600"
"24","0.001200"
"25","0.001600"
"26","0.001400"
"27","0.000600"
"28","0.000700"
"29","0.000700"
"30","0.000400"
"31","0.000100"
"32","0.000200"
"33","0.000100"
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
