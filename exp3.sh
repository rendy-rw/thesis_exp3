#!/bin/sh

START_TIME=$(date +%s)
logger "[IoT]: STARTING FINAL EXPERIMENT at $START_TIME. Duration: 1 minute."

PARSER_PATH="/root/lora_parser"
file="/var/exp3.csv" 
rm -f "$file"

write_csv_header() {
	echo "Timestamp,Node_ID,Msg_Type,Data_ID,Payload_Length,Relative_Time_Sec" > "$file"
	logger "[IoT]: CSV Header written to $file"
}

write_csv_header

while true
do
	now=`date +%s`
	ELAPSED_TIME=$(expr $now - $START_TIME)

	if [ $ELAPSED_TIME -gt 60 ]; then 
		logger "[IoT]: EXPERIMENT COMPLETE. Reached 60 seconds."
		break
	fi

    # ?? PERBAIKAN: Ganti ke direktori 'receive'
    CID=`ls /var/iot/receive/ 2>/dev/null` 

    if [ -n "$CID" ];then
	    for channel in $CID; do

	    # ?? PERBAIKAN: Sekarang channel adalah ID Paket Acak (misal: 32731). Kita TIDAK menggunakannya.
	    
        data_file="/var/iot/receive/$channel"
	    
	    # Log Konfirmasi: Masuk ke loop pemrosesan data.
	    logger "[IoT]: DEBUG: Found packet file: $channel. Processing..."

	    # Cek ID Node di dalam file (Payload di Dragino adalah field ke-3)
	    # Kita ambil string "10009" dari file: 2025-11-04T05:35:06,-114,10009,BINER...
	    NODE_ID=$(head -n 1 "$data_file" | awk -F ',' '{print $3}') 
        
        # Cek apakah ID Node valid (misal, 5 karakter)
        if [ ${#NODE_ID} -lt 5 ]; then
            logger "[IoT]: WARNING: Invalid Node ID extracted: $NODE_ID. Deleting file $channel."
            rm -f "$data_file"
            continue
        fi
        
	    CURRENT_TIME=$(date '+%Y-%m-%dT%H:%M:%S')

	    # Panggil C-Parser
	    # (C-Parser sudah diperbaiki untuk mencari koma ke-3)
	    PARSE_OUTPUT=$("$PARSER_PATH" "$data_file")
	    PARSE_STATUS=$? 

	    if [ "$PARSE_STATUS" -eq 0 ]; then

		    MSG_TYPE=$(echo "$PARSE_OUTPUT" | awk '{print $1}')
		    DATA_ID=$(echo "$PARSE_OUTPUT" | awk '{print $2}')
		    PAYLOAD_LEN=$(echo "$PARSE_OUTPUT" | awk '{print $3}')

		    CSV_LINE="$CURRENT_TIME"",""$NODE_ID"",""$MSG_TYPE"",""$DATA_ID"",""$PAYLOAD_LEN"",""$ELAPSED_TIME"
		    echo "$CSV_LINE" >> "$file"

		    logger "[IoT]: Rx OK (C-Parsed): ID $DATA_ID, Len $PAYLOAD_LEN"
	    else
		    # Log status error ke CSV
		    ERROR_MSG="C-Parser Status $PARSE_STATUS. Output: $PARSE_OUTPUT"
		    logger "[IoT]: ERROR: $ERROR_MSG"
		    echo "$CURRENT_TIME,$NODE_ID,ERROR,$PARSE_STATUS,-1,$ELAPSED_TIME" >> "$file"
	    fi

	    # Hapus file agar tidak diproses berulang kali di loop berikutnya
	    rm -f "$data_file"
    done
    fi

	# Tanpa sleep, loop akan berjalan secepat mungkin
done